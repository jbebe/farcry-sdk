namespace JackAll.Tools.Mab;

/// <summary>
/// A Far Cry 3 clip rewritten as a Far Cry 2 bank, resampled to a whole frame rate.
/// </summary>
/// <remarks>
/// Far Cry 2's sections carry an integer rate and Far Cry 3's a fractional one, so every track is
/// sampled again at <see cref="Rate"/>: rotations slerped between the keys around each frame,
/// translations and the trajectory lerped. Only the first clip is taken; the tag table and event
/// chain stay behind, since their records differ between the games.
/// </remarks>
public static class Fc3MabConverter
{
    public const int Rate = 30;

    /// <summary>Far Cry 2's highest bone id: five mask words.</summary>
    public const int MaxBones = MabClip.MaskWords * 32;

    public static byte[] ToFc2Bank(byte[] fc3)
    {
        Fc3MabClip clip = Fc3MabClip.ParseBank(fc3);
        int lastFrame = Math.Max(0, (int)Math.Round(clip.Duration * Rate));
        var sections = new Dictionary<int, byte[]>();

        if (clip.RootRotation() is { } rootRotation)
        {
            sections[MabClip.SectionRootRotation] = MabEncoder.DenseRotations(
                Resample(rootRotation, lastFrame, Slerp)[0], lastFrame, Rate);
        }
        if (clip.RootTranslation() is { } rootTranslation)
        {
            sections[MabClip.SectionRootTranslation] = MabEncoder.DenseTranslations(
                [0], Resample(rootTranslation, lastFrame, Lerp), lastFrame, Rate);
        }

        List<int> constantRotations = MabClip.MaskBones(clip.Masks[MabClip.MaskConstantRotation]);
        sections[MabClip.SectionConstantRotation] = MabEncoder.ConstantRotations(constantRotations, clip.ConstantRotations());

        List<int> keyed = MabClip.MaskBones(clip.Masks[MabClip.MaskKeyframeRotation]);
        Dictionary<int, List<(int, float[]?)>> keys = clip.KeyframeTracks() is { } keyframes
            ? Resample(keyframes, lastFrame, Slerp)
            : [];
        sections[MabClip.SectionKeyframeRotation] = MabEncoder.KeyframeRotations(keyed, keys, lastFrame, Rate);

        List<int> constantTranslations = MabClip.MaskBones(clip.Masks[MabClip.MaskConstantTranslation]);
        sections[MabClip.SectionConstantTranslation] = MabEncoder.ConstantTranslations(constantTranslations, clip.ConstantTranslations());

        List<int> animated = MabClip.MaskBones(clip.Masks[MabClip.MaskAnimatedTranslation]);
        Dictionary<int, List<(int, float[]?)>> offsets = clip.TranslationTracks() is { } translations
            ? Resample(translations, lastFrame, Lerp)
            : [];
        sections[MabClip.SectionAnimatedTranslation] = MabEncoder.DenseTranslations(animated, offsets, lastFrame, Rate);

        var parts = new MabClipParts
        {
            Masks = [.. clip.Masks.Select(Narrow)],
            ReferenceRotation = clip.ReferenceRotation,
            LoopRotation = clip.LoopRotation,
            Duration = clip.Duration,
            Sections = sections,
        };
        return MabEncoder.AssembleBank(NewFileHeader(), [parts]);
    }

    /// <summary>
    /// What <c>AnimDataHeader</c>'s constructor writes; the engine checks only the version.
    /// </summary>
    public static byte[] NewFileHeader()
        => [(byte)MabFile.VersionFc2, 0, 3, 0, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x7F, 0x7F, 0x7F];

    private static uint[] Narrow(uint[] mask)
        => mask.Skip(MabClip.MaskWords).Any(word => word != 0)
            ? throw new InvalidDataException($"The clip names a bone at or past id {MaxBones}, more than Far Cry 2 addresses.")
            : mask[..MabClip.MaskWords];

    /// <summary>Every bone's value at each frame 0..lastFrame at <see cref="Rate"/>, from its stored frames.</summary>
    private static Dictionary<int, List<(int, float[]?)>> Resample(
        Fc3Track track, int lastFrame, Func<float[], float[], float, float[]> blend)
        => track.Bones.ToDictionary(
            pair => pair.Key,
            pair => Enumerable.Range(0, lastFrame + 1)
                .Select(frame => (frame, (float[]?)Sample(pair.Value, frame * track.Rate / Rate, blend)))
                .ToList());

    private static float[] Sample(List<(int Frame, float[] Value)> keys, float at, Func<float[], float[], float, float[]> blend)
    {
        int next = keys.FindIndex(key => key.Frame >= at);
        if (next < 0)
        {
            return keys[^1].Value;
        }
        if (next == 0 || keys[next].Frame == at)
        {
            return keys[next].Value;
        }
        (int fromFrame, float[] from) = keys[next - 1];
        (int toFrame, float[] to) = keys[next];
        return blend(from, to, (at - fromFrame) / (toFrame - fromFrame));
    }

    private static float[] Lerp(float[] from, float[] to, float t)
        => [.. from.Zip(to, (a, b) => a + ((b - a) * t))];

    private static float[] Slerp(float[] from, float[] to, float t)
    {
        double dot = from.Zip(to, (a, b) => (double)a * b).Sum();
        double sign = dot < 0.0 ? -1.0 : 1.0;
        dot = Math.Min(1.0, Math.Abs(dot));
        double angle = Math.Acos(dot);
        double sin = Math.Sin(angle);
        (double wFrom, double wTo) = sin < 1e-6
            ? (1.0 - t, t)
            : (Math.Sin((1.0 - t) * angle) / sin, Math.Sin(t * angle) / sin);
        double[] q = [.. from.Zip(to, (a, b) => (wFrom * a) + (wTo * sign * b))];
        double length = Math.Sqrt(q.Sum(value => value * value));
        return [.. q.Select(value => (float)(value / length))];
    }
}
