// A sight's reticle laid over the finished frame, from the sight's image: a scope's in its lens, a
// holo's in its window. See src/eyepiece.cpp and src/holo.cpp.

// An illuminated reticle's light: x how much it spreads around its strokes, y how far their insides
// burn toward a hotter shade of their colour. Both nought for a printed one.
float4 Light : register(c0);

// Colour multiplied by cover, with its mip chain.
sampler2D Reticle : register(s0);

// A stroke's inside is where it still covers wholly blurred over a couple of pixels; it burns
// brighter than its edge, past its colour toward white. Its light is its own colour blurred wide,
// added where nothing is covered too.
float4 Lit(float2 uv, float reach) {
    float4 texel = tex2D(Reticle, uv);
    float inside = smoothstep(0.5f, 1.0f, tex2Dbias(Reticle, float4(uv, 0.0f, 1.0f)).a);
    float3 hot = saturate(texel.rgb * 2.0f + 0.2f * texel.a);
    float3 halo = tex2Dbias(Reticle, float4(uv, 0.0f, 2.5f)).rgb +
                  tex2Dbias(Reticle, float4(uv, 0.0f, 4.0f)).rgb;
    return float4(lerp(texel.rgb, hot, inside * Light.y) + halo * Light.x * reach, texel.a);
}

// Within the lens only; `at` is the point from the lens's centre, in lens radii.
float4 ReticlePS(float2 uv : TEXCOORD0, float2 at : TEXCOORD1) : COLOR0 {
    clip(1.0f - length(at));
    return Lit(uv, 1.0f);
}

// The four edges of a holo window's opening, each as (normal x, normal y, offset, 0) so that a point
// in pixels is inside where dot(normal, point) + offset is above nothing.
float4 Edge0 : register(c1);
float4 Edge1 : register(c2);
float4 Edge2 : register(c3);
float4 Edge3 : register(c4);

// A see-through sight's reticle, seen only inside the window's opening; `px` is the pixel.
float4 HoloPS(float2 uv : TEXCOORD0, float2 px : TEXCOORD1) : COLOR0 {
    float inside = min(min(dot(Edge0.xy, px) + Edge0.z, dot(Edge1.xy, px) + Edge1.z),
                       min(dot(Edge2.xy, px) + Edge2.z, dot(Edge3.xy, px) + Edge3.z));
    float cover = saturate(inside + 0.5f);
    clip(cover - 0.002f);
    // The light fades to nothing toward the image's edge, or its blur over a small image shows as a
    // square.
    return Lit(uv, smoothstep(0.0f, 1.0f, 1.0f - 2.0f * length(uv - 0.5f))) * cover;
}
