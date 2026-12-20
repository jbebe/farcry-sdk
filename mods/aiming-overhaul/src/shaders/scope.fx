// The scope's optics: the dark that falls on the lens where the eye's pupil misses the scope's exit
// pupil. See src/scope_shadow.cpp.

// x, y: how far the eye is off the scope's axis, right and up, in metres. z: the screen's width over
// its height. w: how far behind the exit pupil's plane the eye is, in metres.
float4 Eye : register(c0);
// x: the exit pupil's radius, y: the eye's pupil's radius, both in metres. z: how far the dark reaches
// past the lens, in lens radii. w: how dark it gets.
float4 Pupils : register(c1);
// xy: the lens's centre off the screen's, y down. z: its radius, both in screen heights. w: the
// tangent of the angle one lens radius is seen at.
float4 Lens : register(c2);

static const float2 kCentre = float2(0.5f, 0.5f);

// The share of a circle of radius `small` that a circle of radius `large` centred `apart` from it
// covers, nought to one.
float Covered(float apart, float large, float small) {
    if (apart >= large + small) {
        return 0.0f;
    }
    if (apart <= large - small) {
        return 1.0f;
    }
    float a = (apart * apart + large * large - small * small) / (2.0f * apart * large);
    float b = (apart * apart + small * small - large * large) / (2.0f * apart * small);
    float chord = sqrt(max((large + small - apart) * (apart + large - small) *
                               (apart - large + small) * (apart + large + small), 0.0f));
    float area = large * large * acos(clamp(a, -1.0f, 1.0f)) +
                 small * small * acos(clamp(b, -1.0f, 1.0f)) - 0.5f * chord;
    return saturate(area / (3.14159265f * small * small));
}

// Multiplies the scene, only through the glass and blurring a little past its rim. A point of the view
// at the angle F off the axis reaches the plane of the eye, d behind the exit pupil, as a disc of the
// exit pupil's size centred d * F to the far side of the axis; the eye's pupil, centred where the eye
// is, takes of it what they share.
float4 ShadowPS(float2 uv : TEXCOORD0) : COLOR0 {
    float2 at = ((uv - kCentre) * float2(Eye.z, 1.0f) - Lens.xy) / Lens.z;
    float glass = 1.0f - smoothstep(1.0f, Pupils.z, length(at));
    float2 angle = float2(at.x, -at.y) * Lens.w;
    float apart = length(Eye.xy + Eye.w * angle);
    float small = min(Pupils.x, Pupils.y);
    float large = max(Pupils.x, Pupils.y);
    float seen = Covered(max(apart, 1e-6f), large, small);
    float shade = 1.0f - Pupils.w * (1.0f - seen) * glass;
    clip(0.999f - shade);
    return float4(shade, shade, shade, 1.0f);
}
