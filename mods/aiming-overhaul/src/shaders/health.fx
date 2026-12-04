// The player's health in the picture: a soft glow laid over the frame, its colour drained toward
// grey, and grain over it, drawn opaque over the finished frame.

// x: the colour left, nought to one; y: the grain's strength; z: the glow's; w: this frame's seed.
float4 Look : register(c0);
// xy: the grain's cells across and down the screen.
float4 Cells : register(c1);

// A copy of the frame, and the frame blurred wide.
sampler2D Frame : register(s0);
sampler2D Soft : register(s1);

// The values of `cell` and the cells right, below and below right of it, nought to one: a hash
// without sine, even across the screen, as sine's precision falls off with large cells and leaves
// stripes; the four worked out at once.
float4 Hashes(float2 cell) {
    float4 x = frac((cell.x + float4(0.0f, 1.0f, 0.0f, 1.0f)) * 0.1031f);
    float4 y = frac((cell.y + float4(0.0f, 0.0f, 1.0f, 1.0f)) * 0.1031f);
    float4 d = x * (y + 33.33f) + y * (x + 33.33f) + x * (x + 33.33f);
    return frac((x + y + 2.0f * d) * (x + d));
}

float4 HealthPS(float2 uv : TEXCOORD0) : COLOR0 {
    float3 colour = tex2D(Frame, uv).rgb;
    // Screened over itself, the blur lifts the image toward its own soft light.
    float3 soft = tex2D(Soft, uv).rgb;
    colour = 1.0f - (1.0f - colour) * (1.0f - soft * Look.z);
    float grey = dot(colour, float3(0.299f, 0.587f, 0.114f));
    colour = lerp(grey.xxx, colour, Look.x);
    // The grain eased from cell to cell, so no cell shows as a square.
    float2 at = uv * Cells.xy;
    float2 cell = floor(at) + Look.w;
    float2 t = smoothstep(0.0f, 1.0f, frac(at));
    float4 h = Hashes(cell);
    float noise = lerp(lerp(h.x, h.y, t.x), lerp(h.z, h.w, t.x), t.y);
    return float4(saturate(colour + (noise - 0.5f) * Look.y), 1.0f);
}
