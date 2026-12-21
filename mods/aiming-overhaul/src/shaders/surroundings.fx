// The world around the scope at the aim's field of view, laid over the whole screen before the gun
// and the lens are drawn over it, as soft as the view has grown since the scope began to come up;
// and while it comes up or goes down, with no lens, the world as drawn, softened by as much, taken
// from where the gun's black unshaded area is not.

// x: how far the view has softened, nought to one. y: how much of it is laid over what is there.
// z: one where the soft picture's alpha is how much of it there is.
// w: one where its colour is also multiplied by that, to be divided by it here.
float4 Soften : register(c1);
// x: what the colour is multiplied by.
float4 Gain : register(c2);

// The view softened, then as it is.
sampler2D Soft : register(s0);
sampler2D Sharp : register(s1);

float4 SurroundingsPS(float2 uv : TEXCOORD0) : COLOR0 {
    float4 soft = tex2D(Soft, uv);
    float alpha = lerp(soft.a, saturate(soft.a * 4.0f), Soften.w);
    soft.rgb /= lerp(1.0f, max(soft.a, 0.0001f), Soften.w);
    float cover = lerp(1.0f, alpha, Soften.z);
    return float4(lerp(tex2D(Sharp, uv), soft, Soften.x).rgb * Gain.x, Soften.y * cover);
}

// One half-resolution texel.
float4 Texel : register(c0);
sampler2D Colour : register(s0);
// The gun's depth, one where the gun is not.
sampler2D GunDepth : register(s1);

// Nought where the gun is or within two texels of it, which its antialiased edge darkens, else one.
float Free(float2 uv) {
    float free = 1.0f;
    for (int x = -2; x <= 2; x += 2) {
        for (int y = -2; y <= 2; y += 2) {
            free = tex2D(GunDepth, uv + float2(x, y) * Texel.xy).r < 1.0f ? 0.0f : free;
        }
    }
    return free;
}

// The colour times how much of the gun is not there, and that.
float4 MaskPS(float2 uv : TEXCOORD0) : COLOR0 {
    float free = Free(uv);
    return float4(tex2D(Colour, uv).rgb * free, free);
}


// Alpha alone: nought where the gun is.
float4 AlphaPS(float2 uv : TEXCOORD0) : COLOR0 {
    return float4(0.0f, 0.0f, 0.0f, Free(uv));
}
