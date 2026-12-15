// A laser pointer's dot and beam, added over the finished frame.

// x: the dot's radius in pixels. y: how bright the dot is against a sunlit surface, one being as
// bright as one. z: a number that changes each frame, for the speckle. w: the dot's strength left
// at its distance, or the beam's strength.
float4 Laser : register(c0);

// x: one where the gun's depth is bound and hides what is behind it. yz: half a texel of it, across
// and down, on the screen's zero to one.
float4 Gun : register(c1);

// A few pixels of the frame around the dot, shrunk to 4 by 4.
sampler2D Behind : register(s0);
// The gun's depth, one where it is not.
sampler2D GunDepth : register(s1);

// xyz: the dot's and beam's colour, red or green.
float4 Tint : register(c2);

// Nothing where the gun covers the pixel at `screen`, zero to one across the screen, or any of the
// four depth texels around it, as a thin front sight post can fall between them; else one.
float Uncovered(float2 screen) {
    float nearest = min(min(tex2D(GunDepth, screen + float2(-Gun.y, -Gun.z)).r,
                            tex2D(GunDepth, screen + float2(Gun.y, -Gun.z)).r),
                        min(tex2D(GunDepth, screen + float2(-Gun.y, Gun.z)).r,
                            tex2D(GunDepth, screen + float2(Gun.y, Gun.z)).r));
    return Gun.x > 0.0 && nearest < 1.0 ? 0.0 : 1.0;
}

// The dot: `screen` is the pixel's place on the screen, `at` its offset from the dot's middle. The
// brighter the frame behind it, the less of it shows; a dot no brighter than its surface is gone.
float4 DotPS(float2 screen : TEXCOORD0, float2 at : TEXCOORD1) : COLOR0 {
    float3 around = tex2D(Behind, float2(0.25, 0.25)).rgb + tex2D(Behind, float2(0.75, 0.25)).rgb +
                    tex2D(Behind, float2(0.25, 0.75)).rgb + tex2D(Behind, float2(0.75, 0.75)).rgb;
    float brightness = dot(around * 0.25, float3(0.3, 0.59, 0.11));
    float shown = saturate(1.0 - brightness / max(Laser.y, 0.001));
    float r = length(at) / max(Laser.x, 0.001);
    float core = exp(-r * r * 0.9);
    float halo = 0.12 * exp(-r * 0.5);
    float speckle = frac(sin(dot(floor(at) + Laser.z, float2(12.9898, 78.233))) * 43758.5453);
    float shimmer = 1.0 + 0.2 * (speckle - 0.5);
    float3 light = Tint.rgb * (core + halo) + 0.25 * core * core * core;
    return float4(light * shown * shimmer * Laser.w * Uncovered(screen), 0.0);
}

// The beam: `uv` runs along it from the emitter and across it, minus one to one; `screen` is the
// pixel's place on the screen.
float4 BeamPS(float2 uv : TEXCOORD0, float2 screen : TEXCOORD1) : COLOR0 {
    float across = exp(-uv.y * uv.y * 3.0);
    float along = lerp(1.0, 0.3, uv.x);
    return float4(Tint.rgb * (Laser.w * across * along * Uncovered(screen)), 0.0);
}
