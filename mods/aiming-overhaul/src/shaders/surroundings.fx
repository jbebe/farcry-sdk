// The world around the scope at the eye's own field of view, laid down outside the lens before the
// gun is drawn over it, as soft as the view has grown since the scope began to come up; and while
// it comes up or goes down, with no lens, the world as drawn, softened by as much.

// x: the screen's width over its height. yz: the opening's centre off the screen's, y down. w: its
// radius, nought for none. All in screen heights.
float4 Opening : register(c0);
// x: how far the view has softened, nought to one. y: how much of it is laid over what is there.
float4 Soften : register(c1);

// The view softened, then as it is.
sampler2D Soft : register(s0);
sampler2D Sharp : register(s1);

float4 SurroundingsPS(float2 uv : TEXCOORD0) : COLOR0 {
    float2 at = (uv - 0.5f) * float2(Opening.x, 1.0f) - Opening.yz;
    clip(length(at) - Opening.w);
    return float4(lerp(tex2D(Sharp, uv), tex2D(Soft, uv), Soften.x).rgb, Soften.y);
}
