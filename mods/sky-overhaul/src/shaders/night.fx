// The world at night as the eye sees it, drawn over every sample the world drew and none of the sky.

sampler2D Scene : register(s0);

// x  how far colour drains where it is darkest
// y  how far the drained picture turns from grey to what the rods see
// z  the brightness at and above which a pixel keeps all its colour
// w  the brightness below which it keeps none
float4 Gate : register(c71);

// xy  one pixel, in texture coordinates
float4 Pixel : register(c72);

static const float3 LUMA = float3(0.299f, 0.587f, 0.114f);

// The rods' response, which peaks in blue-green, so reds go dark and blues hold.
static const float3 ROD = float3(0.05f, 0.55f, 0.40f);

// The blue-grey of rod vision, at a luminance of one so it turns the hue and not the level.
static const float3 ROD_HUE = float3(0.85f, 1.0f, 1.41f);

float4 MainPS(float2 screen : VPOS) : COLOR0
{
    float3 colour = tex2D(Scene, (screen + 0.5f) * Pixel.xy).rgb;
    float luminance = dot(colour, LUMA);

    // Fires, lamps and headlights are bright enough for the cones, so they keep their colour.
    float drain = Gate.x * (1.0f - smoothstep(Gate.w, Gate.z, luminance));
    float rods = lerp(luminance, dot(colour, ROD), Gate.y);
    colour = lerp(colour, rods * lerp(1.0f, ROD_HUE, Gate.y), drain);

    return float4(max(colour, 0.0f), 1.0f);
}
