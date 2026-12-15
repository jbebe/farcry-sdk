// A scope's lens: the zoomed world's middle, where a shot goes, seen through its glass with
// pincushion distortion, colour fringing, a darkening rim and the coating's tint. See
// src/eyepiece.cpp.

// At the lens's rim, growing toward it from the centre: x how far the view is pulled in, y how far
// red and blue part from green, z how much it darkens.
float4 Glass : register(c0);
// x: the screen's width over its height. yz: the lens's centre off the screen's, y down. w: its
// radius. All in screen heights.
float4 Lens : register(c1);
// rgb: what the coating lets through.
float4 Tint : register(c2);

// The zoomed world, copied.
sampler2D Frame : register(s0);

float4 GlassPS(float2 uv : TEXCOORD0) : COLOR0 {
    float2 aspect = float2(Lens.x, 1.0f);
    float2 at = ((uv - 0.5f) * aspect - Lens.yz) / Lens.w;
    float rim = dot(at, at);
    clip(1.0f - rim);

    // A magnifying eyepiece shows the rim of the view from nearer its centre; red reaches a little
    // wider than green and blue a little narrower.
    float2 seen = at / (1.0f + Glass.x * rim);
    float fringe = Glass.y * rim;
    float2 toUv = Lens.w / aspect;
    float3 colour = float3(tex2D(Frame, 0.5f + seen * (1.0f + fringe) * toUv).r,
                           tex2D(Frame, 0.5f + seen * toUv).g,
                           tex2D(Frame, 0.5f + seen * (1.0f - fringe) * toUv).b);
    colour *= (1.0f - Glass.z * smoothstep(0.3f, 1.0f, rim)) * Tint.rgb;
    return float4(colour, 1.0f);
}
