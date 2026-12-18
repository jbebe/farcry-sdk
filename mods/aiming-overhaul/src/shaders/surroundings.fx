// The world around the scope at the aim's field of view, laid over the whole screen before the gun
// and the lens are drawn over it, as soft as the view has grown since the scope began to come up;
// and while it comes up or goes down, with no lens, the world as drawn, softened by as much.

// x: how far the view has softened, nought to one. y: how much of it is laid over what is there.
float4 Soften : register(c1);

// The view softened, then as it is.
sampler2D Soft : register(s0);
sampler2D Sharp : register(s1);

float4 SurroundingsPS(float2 uv : TEXCOORD0) : COLOR0 {
    return float4(lerp(tex2D(Sharp, uv), tex2D(Soft, uv), Soften.x).rgb, Soften.y);
}
