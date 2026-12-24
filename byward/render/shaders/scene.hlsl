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

// Square texels whose borders are blended over one pixel of the screen.
// After RT64's antialiased pixel scaling (VideoInterfacePS.hlsl), which
// follows https://www.shadertoy.com/view/csX3RH.
float2 soften(float2 uv, float2 across, float2 down)
{
    float2 width = clamp(sqrt(across * across + down * down), 1e-5, 1);
    float2 seam = floor(uv + .5);
    return seam + clamp((uv - seam) / width, -.5, .5);
}

float4 quad_pixel(Pixel p) : SV_Target
{
    float2 across = ddx(p.uv), down = ddy(p.uv);
    float4 c = float4(1, 1, 1, 1);
    if (p.kind.x > .5) {
        // Hard texels on the console: those of moving figures and the screen.
        bool hard = p.kind.x > 1.5;
        if (filter_mode == 1 || (filter_mode == 0 && hard)) c = texel(int2(floor(p.uv)), p.edge);
        else if (filter_mode == 3) c = blend(soften(p.uv, across, down), p.edge, false);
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
    if (scaling == 0) at = soften(at, ddx(at), ddy(at));
    if (scaling == 2) at = floor(at) + .5;
    return float4(picture.SampleLevel(linear_clamp, at / size, 0).rgb, 1);
}
