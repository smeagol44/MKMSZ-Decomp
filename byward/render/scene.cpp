#include "scene.hpp"
#include "shaders/compiled.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr SDL_GPUTextureFormat FORMAT = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;

struct Vertex {
    float at[3], uv[2], edge[4];
    uint32_t tint;
    float kind[2];
};
struct View { float zoom[2], unused[2]; };
struct Look { Uint32 filter, scaling; float size[2]; };

enum { QUAD_VERTEX, QUAD_PIXEL, SCALE_VERTEX, SCALE_PIXEL };

SDL_GPUShader *load(SDL_GPUDevice *d, const CompiledShader &s)
{
    bool dxbc = (SDL_GetGPUShaderFormats(d) & SDL_GPU_SHADERFORMAT_SPIRV) == 0;
    SDL_GPUShaderCreateInfo info{};
    info.code = dxbc ? s.dxbc : s.spirv;
    info.code_size = dxbc ? s.dxbc_size : s.spirv_size;
    info.entrypoint = s.entry;
    info.format = dxbc ? SDL_GPU_SHADERFORMAT_DXBC : SDL_GPU_SHADERFORMAT_SPIRV;
    info.stage = s.pixel ? SDL_GPU_SHADERSTAGE_FRAGMENT : SDL_GPU_SHADERSTAGE_VERTEX;
    info.num_samplers = s.pixel;
    info.num_uniform_buffers = s.uniforms;
    return SDL_CreateGPUShader(d, &info);
}
}

bool ScenePass::open(SDL_GPUDevice *d)
{
    if (scaling) return true;
    for (int i = 0; i < 4; ++i)
        if (!shaders[i] && !(shaders[i] = load(d, scene_shaders[i]))) return false;
    SDL_GPUSamplerCreateInfo linear{};
    linear.min_filter = linear.mag_filter = SDL_GPU_FILTER_LINEAR;
    linear.address_mode_u = linear.address_mode_v = linear.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    if (!sampler && !(sampler = SDL_CreateGPUSampler(d, &linear))) return false;
    SDL_GPUColorTargetDescription color{};
    color.format = FORMAT;
    SDL_GPUGraphicsPipelineCreateInfo info{};
    info.vertex_shader = shaders[SCALE_VERTEX];
    info.fragment_shader = shaders[SCALE_PIXEL];
    info.target_info.color_target_descriptions = &color;
    info.target_info.num_color_targets = 1;
    scaling = SDL_CreateGPUGraphicsPipeline(d, &info);
    return scaling != nullptr;
}

SDL_GPUGraphicsPipeline *ScenePass::quads(SDL_GPUDevice *d, SDL_GPUSampleCount samples)
{
    if (drawing[samples]) return drawing[samples];
    SDL_GPUVertexBufferDescription buffer{};
    buffer.pitch = sizeof(Vertex);
    const SDL_GPUVertexAttribute fields[] = {
        {0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(Vertex, at)},
        {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, offsetof(Vertex, uv)},
        {2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, offsetof(Vertex, edge)},
        {3, 0, SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM, offsetof(Vertex, tint)},
        {4, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, offsetof(Vertex, kind)}};
    // The shader has multiplied by coverage already. Zero coverage with some
    // color is light.
    SDL_GPUColorTargetDescription color{};
    color.format = FORMAT;
    color.blend_state.enable_blend = true;
    color.blend_state.src_color_blendfactor = color.blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
    color.blend_state.dst_color_blendfactor = color.blend_state.dst_alpha_blendfactor =
        SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    color.blend_state.color_blend_op = color.blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
    SDL_GPUGraphicsPipelineCreateInfo info{};
    info.vertex_shader = shaders[QUAD_VERTEX];
    info.fragment_shader = shaders[QUAD_PIXEL];
    info.vertex_input_state = {&buffer, 1, fields, SDL_arraysize(fields)};
    info.rasterizer_state.enable_depth_clip = true;
    info.multisample_state.sample_count = samples;
    info.target_info.color_target_descriptions = &color;
    info.target_info.num_color_targets = 1;
    return drawing[samples] = SDL_CreateGPUGraphicsPipeline(d, &info);
}

bool ScenePass::reserve(SDL_GPUDevice *d, std::size_t count)
{
    if (count <= room) return true;
    if (corners) SDL_ReleaseGPUBuffer(d, corners);
    if (order) SDL_ReleaseGPUBuffer(d, order);
    if (upload) SDL_ReleaseGPUTransferBuffer(d, upload);
    room = 0;
    const std::size_t wanted = std::max<std::size_t>(1024, count + count / 2);
    const Uint32 vertices = Uint32(wanted * 4 * sizeof(Vertex)), indices = Uint32(wanted * 6 * sizeof(Uint32));
    SDL_GPUBufferCreateInfo buffer{SDL_GPU_BUFFERUSAGE_VERTEX, vertices, 0};
    corners = SDL_CreateGPUBuffer(d, &buffer);
    buffer = {SDL_GPU_BUFFERUSAGE_INDEX, indices, 0};
    order = SDL_CreateGPUBuffer(d, &buffer);
    SDL_GPUTransferBufferCreateInfo transfer{SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, vertices + indices, 0};
    upload = SDL_CreateGPUTransferBuffer(d, &transfer);
    if (!corners || !order || !upload) return false;
    room = wanted;
    return true;
}

bool ScenePass::target(SDL_GPUDevice *d, Target &t, int w, int h, SDL_GPUSampleCount samples)
{
    if (t.texture && t.w == w && t.h == h && t.samples == samples) return true;
    if (t.texture) SDL_ReleaseGPUTexture(d, t.texture);
    SDL_GPUTextureCreateInfo info{};
    info.format = FORMAT;
    info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
    if (samples == SDL_GPU_SAMPLECOUNT_1) info.usage |= SDL_GPU_TEXTUREUSAGE_SAMPLER;
    info.width = Uint32(w);
    info.height = Uint32(h);
    info.layer_count_or_depth = info.num_levels = 1;
    info.sample_count = samples;
    t = {SDL_CreateGPUTexture(d, &info), w, h, samples};
    return t.texture != nullptr;
}

SDL_GPUTexture *ScenePass::draw(SDL_GPUDevice *d, SDL_GPUCommandBuffer *cmd, SDL_GPUTexture *atlas, const SceneLook &look,
                                const SceneQuad *quad, std::size_t count, int w, int h)
{
    if (!open(d) || !reserve(d, count)) return nullptr;
    int samples = look.samples >= 8 ? 3 : look.samples >= 4 ? 2 : look.samples >= 2 ? 1 : 0;
    while (samples && !SDL_GPUTextureSupportsSampleCount(d, FORMAT, SDL_GPUSampleCount(samples))) --samples;
    const auto sampling = SDL_GPUSampleCount(samples);
    const int lines = look.lines ? int(look.lines) : h;
    const int across = lines == h ? w : std::max(1, int(std::lround(double(lines) * w / h)));
    const bool scaled = lines != h;
    Target &out = scaled ? plain : shown;
    if (!target(d, shown, w, h, SDL_GPU_SAMPLECOUNT_1) || !target(d, out, across, lines, SDL_GPU_SAMPLECOUNT_1) ||
        (samples && !target(d, many, across, lines, sampling)) || !quads(d, sampling))
        return nullptr;
    auto plainly = quads(d, SDL_GPU_SAMPLECOUNT_1);
    if (!plainly) return nullptr;

    if (count) {
        auto bytes = static_cast<Uint8 *>(SDL_MapGPUTransferBuffer(d, upload, true));
        if (!bytes) return nullptr;
        auto v = reinterpret_cast<Vertex *>(bytes);
        auto index = reinterpret_cast<Uint32 *>(bytes + room * 4 * sizeof(Vertex));
        for (std::size_t i = 0; i < count; ++i) {
            const SceneQuad &q = quad[i];
            for (int j = 0; j < 4; ++j) {
                const SceneCorner &c = q.corner[j];
                *v++ = {{c.x, c.y, c.z}, {c.u, c.v}, {float(q.left), float(q.top), float(q.right), float(q.bottom)},
                        c.tint, {float(q.texture), float(q.light)}};
            }
            for (int j : {1, 0, 3, 1, 3, 2}) *index++ = Uint32(4 * i + std::size_t(j));
        }
        SDL_UnmapGPUTransferBuffer(d, upload);
        auto copy = SDL_BeginGPUCopyPass(cmd);
        SDL_GPUTransferBufferLocation from{upload, 0};
        SDL_GPUBufferRegion to{corners, 0, Uint32(count * 4 * sizeof(Vertex))};
        SDL_UploadToGPUBuffer(copy, &from, &to, true);
        from.offset = Uint32(room * 4 * sizeof(Vertex));
        to = {order, 0, Uint32(count * 6 * sizeof(Uint32))};
        SDL_UploadToGPUBuffer(copy, &from, &to, true);
        SDL_EndGPUCopyPass(copy);
    }

    SDL_GPUColorTargetInfo color{};
    color.clear_color = {0, 0, 0, 1};
    color.load_op = SDL_GPU_LOADOP_CLEAR;
    color.cycle = true;
    if (samples) {
        color.texture = many.texture;
        color.resolve_texture = out.texture;
        color.store_op = SDL_GPU_STOREOP_RESOLVE;
        color.cycle_resolve_texture = true;
    } else {
        color.texture = out.texture;
        color.store_op = SDL_GPU_STOREOP_STORE;
    }
    auto pass = SDL_BeginGPURenderPass(cmd, &color, 1, nullptr);
    if (!pass) return nullptr;
    const View view{{look.focal / look.half_width, look.focal / look.half_height}, {}};
    Look settings{Uint32(look.filter), Uint32(look.scaling), {float(across), float(lines)}};
    // Fine quads come after the picture has got its size.
    std::size_t coarse = count;
    if (scaled) coarse = std::size_t(std::find_if(quad, quad + count, [](const SceneQuad &q) { return q.fine != 0; }) - quad);
    auto draw = [&](SDL_GPUGraphicsPipeline *with, std::size_t first, std::size_t end) {
        if (first == end) return;
        SDL_BindGPUGraphicsPipeline(pass, with);
        SDL_GPUBufferBinding vertices{corners, 0}, indices{order, 0};
        SDL_BindGPUVertexBuffers(pass, 0, &vertices, 1);
        SDL_BindGPUIndexBuffer(pass, &indices, SDL_GPU_INDEXELEMENTSIZE_32BIT);
        SDL_GPUTextureSamplerBinding texels{atlas, sampler};
        SDL_BindGPUFragmentSamplers(pass, 0, &texels, 1);
        SDL_PushGPUVertexUniformData(cmd, 0, &view, sizeof view);
        SDL_PushGPUFragmentUniformData(cmd, 0, &settings, sizeof settings);
        SDL_DrawGPUIndexedPrimitives(pass, Uint32((end - first) * 6), 1, Uint32(first * 6), 0, 0);
    };
    draw(drawing[samples], 0, coarse);
    SDL_EndGPURenderPass(pass);
    if (!scaled) return shown.texture;

    SDL_GPUColorTargetInfo full{};
    full.texture = shown.texture;
    full.load_op = SDL_GPU_LOADOP_DONT_CARE;
    full.store_op = SDL_GPU_STOREOP_STORE;
    full.cycle = true;
    pass = SDL_BeginGPURenderPass(cmd, &full, 1, nullptr);
    if (!pass) return nullptr;
    SDL_BindGPUGraphicsPipeline(pass, scaling);
    SDL_GPUTextureSamplerBinding source{plain.texture, sampler};
    SDL_BindGPUFragmentSamplers(pass, 0, &source, 1);
    SDL_PushGPUFragmentUniformData(cmd, 0, &settings, sizeof settings);
    SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
    draw(plainly, coarse, count);
    SDL_EndGPURenderPass(pass);
    return shown.texture;
}

void ScenePass::close(SDL_GPUDevice *d)
{
    for (auto s : shaders)
        if (s) SDL_ReleaseGPUShader(d, s);
    for (auto p : drawing)
        if (p) SDL_ReleaseGPUGraphicsPipeline(d, p);
    if (scaling) SDL_ReleaseGPUGraphicsPipeline(d, scaling);
    if (sampler) SDL_ReleaseGPUSampler(d, sampler);
    if (corners) SDL_ReleaseGPUBuffer(d, corners);
    if (order) SDL_ReleaseGPUBuffer(d, order);
    if (upload) SDL_ReleaseGPUTransferBuffer(d, upload);
    for (Target *t : {&many, &plain, &shown})
        if (t->texture) SDL_ReleaseGPUTexture(d, t->texture);
    *this = ScenePass{};
}
