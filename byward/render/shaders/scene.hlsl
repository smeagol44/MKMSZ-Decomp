// The scene pass of byward/render/scene.cpp. build.py compiles it for Vulkan
// and Direct3D 12 into compiled.h.

// ---- Textured quads in view space

cbuffer View : register(b0, space1)
{
    float2 zoom; // clip units per unit of a corner at distance 1
    float2 unused;
};

cbuffer Look : register(b0, space3)
{
    uint filter_mode; // SceneFilter
    uint scaling;     // SceneScaling
    float2 size;      // of the picture that is scaled
};

Texture2D<float4> picture : register(t0, space2);
SamplerState linear_clamp : register(s0, space2);

struct Corner
{
    float3 at : TEXCOORD0;   // right, down, away
    float2 uv : TEXCOORD1;   // in texels, centers at .5
    float4 edge : TEXCOORD2; // first and last texel that may be read
    float4 tint : TEXCOORD3;
    float2 kind : TEXCOORD4; // SceneTexture, and 1 for light added to what is behind
};

struct Pixel
{
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
    nointerpolation float4 edge : TEXCOORD1;
    // The console interpolates colors across the screen, textures in depth.
    noperspective float4 tint : TEXCOORD2;
    nointerpolation float2 kind : TEXCOORD3;
};

Pixel quad_vertex(Corner c)
{
    Pixel p;
    // No depth buffer. The near plane at distance 1 cuts off what is behind.
    p.position = float4(c.at.x * zoom.x, -c.at.y * zoom.y, c.at.z - 1, c.at.z);
    p.uv = c.uv;
    p.edge = c.edge;
    p.tint = c.tint;
    p.kind = c.kind;
    return p;
}

// Colors weighted by coverage, so that clear texels don't bleed.
float4 texel(int2 at, float4 edge)
{
    float4 c = picture.Load(int3(clamp(at, int2(edge.xy), int2(edge.zw)), 0));
    return float4(c.rgb * c.a, c.a);
}

float4 blend(float2 uv, float4 edge, bool console)
{
    float2 low = floor(uv - .5);
    float2 f = uv - .5 - low;
    int2 at = int2(low);
    float4 a = texel(at, edge), b = texel(at + int2(1, 0), edge);
    float4 c = texel(at + int2(0, 1), edge), d = texel(at + int2(1, 1), edge);
    if (!console) return lerp(lerp(a, b, f.x), lerp(c, d, f.x), f.y);
    // The console blends the nearest three, or all four in their middle.
    if (all(abs(f - .5) < 1.0 / 64)) return (a + b + c + d) / 4;
    return f.x + f.y < 1 ? a + f.x * (b - a) + f.y * (c - a)
                         : d + (1 - f.x) * (c - d) + (1 - f.y) * (b - d);
}

// The average color of square texels under one pixel of the screen.
//
// Take one axis of the texture. Let a texel be 1 long and the pixel w long,
// around u: it reaches from u - w/2 to its end e = u + w/2. While w <= 1 no
// more than two texels lie under it, floor(u - w/2) and floor(e). The part
// beyond the seam between them is e - floor(e) long, so that the second texel
// has a share of (e - floor(e)) / w. If both are the same texel, that exceeds 1.
// The axes don't depend on each other, so the shares of the four texels are
// products.
//
// A pixel is a square on the screen. One step across moves a texels along the
// axis, one step down b. Seen along the axis the square is spread like the sum
// of two even spreads of a and b, whose variance is (a*a + b*b) / 12. An even
// spread with that variance is sqrt(a*a + b*b) long: that is w. Beyond one
// texel w stays 1, which blends neighbors.
float4 cover(float2 uv, float2 across, float2 down, float4 edge)
{
    float2 w = clamp(sqrt(across * across + down * down), 1e-5, 1);
    float2 end = uv + w / 2;
    float2 share = min((end - floor(end)) / w, 1);
    int2 first = int2(floor(uv - w / 2)), last = int2(floor(end));
    float4 upper = (1 - share.x) * texel(first, edge) + share.x * texel(int2(last.x, first.y), edge);
    float4 lower = (1 - share.x) * texel(int2(first.x, last.y), edge) + share.x * texel(last, edge);
    return (1 - share.y) * upper + share.y * lower;
}

float4 quad_pixel(Pixel p) : SV_Target
{
    float2 across = ddx(p.uv), down = ddy(p.uv);
    float4 c = float4(1, 1, 1, 1);
    if (p.kind.x > .5) {
        // Hard texels on the console: those of moving figures and the screen.
        bool hard = p.kind.x > 1.5;
        if (filter_mode == 1 || (filter_mode == 0 && hard)) c = texel(int2(floor(p.uv)), p.edge);
        else if (filter_mode == 3) c = cover(p.uv, across, down, p.edge);
        else c = blend(p.uv, p.edge, filter_mode == 0);
    }
    c *= p.tint.a;
    return float4(c.rgb * p.tint.rgb, p.kind.y > .5 ? 0 : c.a);
}

// ---- The finished picture, scaled to the window

struct Screen
{
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
};

Screen scale_vertex(uint id : SV_VertexID)
{
    Screen s;
    s.uv = float2((id << 1) & 2, id & 2);
    s.position = float4(s.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return s;
}

float4 scale_pixel(Screen s) : SV_Target
{
    float2 at = s.uv * size;
    float2 across = ddx(at), down = ddy(at);
    // The finished picture is opaque.
    if (scaling == 0) return float4(cover(at, across, down, float4(0, 0, size - 1)).rgb, 1);
    if (scaling == 2) at = floor(at) + .5;
    return float4(picture.SampleLevel(linear_clamp, at / size, 0).rgb, 1);
}
