/* Temple's camera room. Stock package decoding, vertex indexing and
 * projection with a host-owned mesh, palette atlas and painter's list. */
#include "temple.h"
#include "image.h"
#include "file_package.h"
#include "transform.h"
#include <stdlib.h>
#include <string.h>

typedef uint8_t byte;
typedef uint16_t u16;
typedef uint32_t u32;
typedef byte Color[4];
typedef struct { short x,y,z; } SceneVertex;
typedef struct { short x,y,z; u16 value; } RawCorner;
typedef struct { RawCorner corners[4]; u16 uv2,uv3; } RawFace;
typedef struct { short x,y,z,sx,sy; } Projected;
typedef struct { float x,y,z; } Translation;
enum { PI_CACHE_OP = 2, OBJECTS = SCENE_OBJECTS, TILES = 232, MAX_FACES = 172, LIGHTS = 5283, TREE_WORDS = 1024 };
static const struct { u32 address; const char *name; } symbols[] = {
#include "temple_symbols.inc"
};
#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
static unsigned scene_calls[COUNT(symbols)];

/* ROM loads happen before the player thread starts. Afterwards only the
 * presentation thread uses the scene work buffers. */
static const byte *image;
static u32 chunk[PACKAGE_CHUNK_BYTES/4];
static struct { PackagePhrase table[PACKAGE_SLOTS]; byte literal[256]; } dictionary;
static void *field_80112014 = &dictionary;
PackagePhrase *field_801114E8;
static SceneVertex *mesh_output;
static Projected projected[MAX_FACES*4];
static int field_80111DBC, field_802C177C, field_802C1780, field_802C1784;
Transform field_802C1768;
float field_801114F8[3][3], field_8011151C, field_80111520, field_80111524;
static Translation translation;
static float field_802C1A08 = 256;

static void pi_transfer_wait(u32 start, void *dst, u32 size, int operation)
{
    (void)operation;
    u32 *words = dst;
    for (u32 j = 0; j < size/4; ++j) words[j] = be32(image + start + j*4);
    for (u32 j = size/4; j < COUNT(chunk); ++j) words[j] = 0;
}

#include "temple.inc"

void temple_report(Visit visitor, void *context)
{
    for (unsigned i = 0; i < COUNT(symbols); ++i)
        if (scene_calls[i]) visitor(context, symbols[i].address, symbols[i].name, scene_calls[i]);
}

typedef struct {
    Transform transform;
    int faces, first, colors, vertices;
    SceneVertex *mesh;
} Object;
typedef struct {
    const byte *pixels;
    int w,h;
    bool packed;
} Texture;
typedef struct { int x,y; } Origin;
typedef struct Temple {
    Object objects[OBJECTS];
    RawFace faces[QUAD_LIMIT];
    SceneVertex coordinates[QUAD_LIMIT*4];
    Color light[LIGHTS][4];
    int left, right, top, bottom;
    u32 leaves[TREE_WORDS];
    u16 ids[8192];
    Origin tiles[TILES];
    u32 atlas[ATLAS_SIDE*ATLAS_SIDE];
    TempleQuad quads[QUAD_LIMIT];
    TempleView view;
} Temple;

static int half(const byte *p) { return (int16_t)be16(p); }
static int word(const byte *p) { return (int32_t)be32(p); }

static bool build_mesh(Temple *t, const byte *s, size_t length)
{
    /* scene_link_tables, file 61. Resolve reused meshes separately from
     * the one-based extra links. No animated transform updates here. */
    if (be32(s) != 0xaabbccdd || word(s+4) != OBJECTS || word(s+8) != QUAD_LIMIT)
        return false;
    const byte *records = s + 24;
    const byte *faces = records + OBJECTS*72;
    int colors = 0;
    for (int j = 0; j < OBJECTS; ++j) {
        const byte *r = records + 72*j;
        Object *o = &t->objects[j];
        o->faces = word(r);
        if (o->faces < 0 || o->faces > MAX_FACES) return false;
        for (int k = 0; k < 9; ++k) o->transform.m[k/3][k%3] = half(r+24+2*k);
        o->transform.x = word(r+44);
        o->transform.y = word(r+48);
        o->transform.z = word(r+52);
        if (half(r+58) > 0) faces += 32*half(r+58);
        if (!word(r+64)) {
            o->colors = colors;
            colors += o->faces;
        }
    }
    const byte *extras = faces + 36*QUAD_LIMIT;
    int total = 0;
    for (int j = 0; j < OBJECTS; ++j) {
        Object *o = &t->objects[j];
        if (!o->faces) continue;
        const byte *record = records + j*72;
        int link = word(record+64), source = word(record+4);
        if (link < 0 || link > OBJECTS) return false;
        if (link) o->colors = t->objects[link-1].colors;
        if (o->colors + o->faces > colors) return false;
        if (source != -1) {
            if (source < 0 || source >= j || t->objects[source].faces != o->faces) return false;
            o->first = t->objects[source].first;
            o->mesh = t->objects[source].mesh;
            o->vertices = t->objects[source].vertices;
            continue;
        }
        o->first = total;
        if (total + o->faces > QUAD_LIMIT) return false;
        for (int k = 0; k < o->faces; ++k) {
            RawFace *f = &t->faces[total+k];
            const byte *raw = faces + 36*(total+k);
            for (int a = 0; a < 4; ++a) {
                const byte *p = raw + 8*a;
                f->corners[a] = (RawCorner){half(p),half(p+2),half(p+4),be16(p+6)};
            }
            f->uv2 = be16(raw+32);
            f->uv3 = be16(raw+34);
        }
        mesh_output = t->coordinates + 4*total;
        o->mesh = scene_index_face_vertices(&t->faces[total], o->faces, &o->vertices);
        total += o->faces;
    }
    if (total != QUAD_LIMIT || colors != LIGHTS) return false;
    const byte *tree = extras + 16*colors;
    const byte *ids = tree + 24 + 4*TREE_WORDS;
    if (word(tree) != 10 || ids > s+length || length-(size_t)(ids-s) > sizeof(t->ids)) return false;
    t->left = word(tree+8); t->bottom = word(tree+12);
    t->right = word(tree+16); t->top = word(tree+20);
    size_t links = (length-(size_t)(ids-s))/2;
    for (size_t j = 0; j < links; ++j) t->ids[j] = be16(ids+2*j);
    for (unsigned j = 0; j < TREE_WORDS; ++j) {
        u32 packed = t->leaves[j] = be32(tree+24+4*j);
        if ((packed >> 24) && (packed & 0xffffff) + (packed >> 24) > links) return false;
    }
    memcpy(t->light, extras, 16*colors);
    for (int j = 0; j < colors; ++j) draw_brighten_quad_rgb(t->light[j]);
    return true;
}

/* File 64 stores indexed images and palettes separately. A tile from 62
 * can address a subrect of an image. Deduplicate full (image,palette)
 * pairs so the recovered absolute UVs still address the same texels. */
static bool build_atlas(Temple *t, const byte *bank, const byte *tiles)
{
    Texture textures[1024] = {0};
    const byte *palettes[512] = {0};
    if (word(bank) != 116 || word(bank+4) != 45 || word(tiles) != TILES) return false;
    const byte *p = bank+8;
    for (int j = 0; j < word(bank); ++j) {
        int w = p[5] ? p[5] : 256, h = be16(p+6);
        unsigned slot = be16(p+8), packed = be32(p) >> 31;
        if (slot >= COUNT(textures)) return false;
        p += 12;
        textures[slot] = (Texture){p,w,h,packed != 0};
        p += (((w*h) >> packed) + 3) & ~3;
    }
    for (int j = 0; j < word(bank+4); ++j) {
        unsigned slot = be16(p+2);
        if (slot >= COUNT(palettes)) return false;
        palettes[slot] = p;
        p += 4 + 2*be16(p);
    }
    unsigned keys[TILES] = {0};
    int x = 0, y = 0, row = 0;
    for (int j = 0; j < QUAD_LIMIT; ++j) {
        RawCorner *v = t->faces[j].corners;
        unsigned tile = v[0].value - 0x800u, palette = v[1].value + 0x80u;
        if (tile >= TILES || palette >= COUNT(palettes) || !palettes[palette]) return false;
        unsigned slot = be16(tiles+6+8*tile);
        if (slot >= COUNT(textures) || !textures[slot].pixels) return false;
        unsigned key = slot | (palette << 16);
        if (keys[tile] && keys[tile] != key) return false;
        unsigned k = 0;
        while (k < TILES && keys[k] != key) ++k;
        keys[tile] = key;
        if (k < TILES) {
            t->tiles[tile] = t->tiles[k];
            continue;
        }
        Texture tex = textures[slot];
        const byte *pal = palettes[palette];
        if (x + tex.w > ATLAS_SIDE) {
            y += row;
            x = row = 0;
        }
        if (y + tex.h > ATLAS_SIDE) return false;
        t->tiles[tile] = (Origin){x,y};
        for (int n = 0; n < tex.w*tex.h; ++n) {
            unsigned index = tex.packed ? (tex.pixels[n/2] >> ((1-(n&1))*4)) & 15 : tex.pixels[n];
            if (index >= be16(pal)) return false;
            t->atlas[(y+n/tex.w)*ATLAS_SIDE + x+n%tex.w] = color(be16(pal+4+2*index));
        }
        x += tex.w;
        if (row < tex.h) row = tex.h;
    }
    return true;
}

static bool load_blocks(FighterMedia *m, const byte *geo)
{
    if (word(geo) != 0x112233 || word(geo+4) != 26) return false;
    const int walls[] = {18,0};
    for (unsigned i = 0; i < COUNT(walls); ++i) {
        const byte *p = geo + 8 + 60*walls[i];
        m->walls[i] = (Block){word(p),word(p+4),word(p+8),word(p+12),word(p+16),
                              word(p+20),be32(p+24)};
    }
    const byte *floor = geo + 12 + 60*26 + 184*5;
    if (word(floor+12) != 3 || word(floor+4) || half(floor+18) ||
        half(floor+26) || half(floor+34)) return false;
    m->floor_min = word(floor) + half(floor+16);
    m->floor_max = word(floor) + half(floor+32);
    return true;
}

void temple_unpack(const byte *rom, u32 start, u32 length, byte *target)
{
    image=rom;
    init_package_dictionary();
    decode_package_codes(start,length,target);
    image=NULL;
}

bool temple_load(FighterMedia *m, const byte *rom)
{
    /* These bounds are specific to the authenticated revision. The
     * recovered decompressor must never be handed an arbitrary stream. */
    static const struct { u32 start, end, bytes; } files[] = {
        {0x523370,0x53f220,222142}, {0x542b60,0x56d670,254542}, {0x56d670,0x56dd20,6720}
    };
    Temple *t = m->temple = calloc(1, sizeof(Temple));
    if (!t) return false;
    byte *work = malloc(files[1].bytes);
    if (!work) return false;
    image = rom;
    memset(scene_calls, 0, sizeof(scene_calls));
    init_package_dictionary();
    bool ok = true;
    for (unsigned i = 0; ok && i < COUNT(files); ++i) {
        u32 start = files[i].start;
        if (be32(rom+start) != files[i].bytes) { ok = false; break; }
        decode_package_codes(start, files[i].end-start, work);
        if (i == 0) ok = build_mesh(t, work, files[i].bytes);
        if (i == 1) ok = build_atlas(t, work, rom+0x53f220);
        if (i == 2) ok = load_blocks(m, work);
    }
    free(work);
    image = NULL;
    return ok;
}

/* Walk the packed camera tree without turning 32-bit indices into native
 * addresses in the source records. */
static u32 select_leaf(const Temple *t, int x, int y)
{
    int low[] = {t->left,t->bottom}, high[] = {t->right,t->top}, pos[] = {x,y};
    unsigned leaf = 0;
    for (int i = 0; i < 10; ++i) {
        int axis = i & 1;
        int mid = (low[axis] + high[axis]) >> 1;
        leaf *= 2;
        if (pos[axis] > mid) {
            low[axis] = mid;
            ++leaf;
        } else high[axis] = mid;
    }
    return t->leaves[leaf];
}

static int back_to_front(const void *first, const void *second)
{
    const TempleQuad *a = first, *b = second;
    if (a->depth == b->depth) return a->order - b->order;
    return b->depth - a->depth;
}

static bool project_face(Temple *t, const Projected *points, RawFace *face, Color *light)
{
    RawCorner *v = face->corners;
    Origin origin = t->tiles[v[0].value - 0x800];
    TempleQuad q = {0};
    unsigned outside = 15;
    for (int a = 0; a < 4; ++a) {
        const Projected *p = &points[v[a].x];
        if (p->z <= 8) return true;
        outside &= (p->sx < -256) | (p->sx > 256) << 1 | (p->sy < -144) << 2 | (p->sy > 144) << 3;
        q.depth += p->z;
        u32 tint = light[a][0] | light[a][1] << 8 | light[a][2] << 16 | 0xff000000u;
        q.p[a] = (TemplePoint){p->sx,p->sy,origin.x+v[a].y/32,origin.y+v[a].z/32,tint};
    }
    TemplePoint *p = q.p;
    int64_t area = (int64_t)(p[1].x-p[0].x)*(p[2].y-p[0].y) -
                   (int64_t)(p[1].y-p[0].y)*(p[2].x-p[0].x);
    if (outside || area <= 0) return true;
    if (t->view.count == QUAD_LIMIT) return false;
    q.order = (int)t->view.count;
    t->quads[t->view.count++] = q;
    return true;
}

const TempleView *temple_camera(Temple *t, int camera, int y, int z, const ScenePose *pose)
{
    t->view = (TempleView){t->atlas,t->quads,0,camera};
    u32 leaf = select_leaf(t, camera, y);
    for (unsigned i = 0; i < (leaf >> 24); ++i) {
        unsigned id = t->ids[(leaf & 0xffffff)+i];
        if (id >= OBJECTS) return NULL;
        Object *o = &t->objects[id];
        if (!o->faces) continue;
        Transform m = o->transform;
        if (pose) {
            if (!pose[id].visible) continue;
            m.x = pose[id].x;
            m.y = pose[id].y;
            m.z = pose[id].z;
            memcpy(m.m, pose[id].matrix, sizeof(m.m));
        }
        m.x -= camera;
        m.y -= y;
        m.z -= z;
        transform_install_rotation(m.m);
        transform_install_translation(&m);
        translation = (Translation){field_8011151C,field_80111520,field_80111524};
        Projected *points = scene_project_vertices(o->mesh, o->vertices);
        for (int j = 0; j < o->faces; ++j)
            if (!project_face(t, points, &t->faces[o->first+j], t->light[o->colors+j])) return NULL;
    }
    qsort(t->quads, t->view.count, sizeof(TempleQuad), back_to_front);
    return t->view.count ? &t->view : NULL;
}

const TempleView *temple_view(Temple *t, int player_x)
{
    int camera = player_x*9/10;
    if (t->view.count && camera == t->view.camera_x) return &t->view;
    return temple_camera(t,camera,-184,-512,NULL);
}
