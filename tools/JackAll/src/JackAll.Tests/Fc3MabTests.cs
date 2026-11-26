using System.Buffers.Binary;
using JackAll.Tools.Mab;

namespace JackAll.Tests;

/// <summary>
/// A Far Cry 3 bank decodes section by section, and converts to a Far Cry 2 bank that plays the same
/// pose at the same time.
/// </summary>
public sealed class Fc3MabTests
{
    // Packed bone translations, float trajectory: a leopard's 47 bones.
    private const string Leopard = "Mab/Fc3/leopard_fulb_sneakcycle_+000fw_nowep.mab";

    // Both packed: a tapir jog that travels 1.71 m in 16 bits.
    private const string Tapir = "Mab/Fc3/atapir_fulb_jogcycle_+000fw_nowep.mab";

    // Packed trajectory, float bone translations: a coral-reef shoal animated as one rig.
    private const string Shoal = "Mab/Fc3/crfish_group_idle_+000fw_nowep.mab";

    // The leopard's clip as the Xbox 360 prototype stores it: version 0x60, big-endian.
    private const string XboxLeopard = "Mab/Fc3/Xbox360/leopard_fulb_sneakcycle_+000fw_nowep.mab";

    [Fact]
    [Trait("Category", "RequiresFixture")]
    public void Fixtures_are_present() => Fixture.AssertPresent(Leopard, Tapir, Shoal, XboxLeopard);

    [Fact]
    public void An_Xbox_360_bank_converts_to_the_same_bank_as_the_PC_one()
    {
        if (Fixture.Read(XboxLeopard) is not { } xbox || Fixture.Read(Leopard) is not { } pc)
        {
            return;
        }

        Assert.Equal(Fc3MabConverter.ToFc2Bank(pc), Fc3MabConverter.ToFc2Bank(xbox));
    }

    [Theory]
    [InlineData(Leopard, 1)]
    [InlineData(Tapir, 3)]
    [InlineData(Shoal, 2)]
    public void Each_mask_names_the_tracks_its_section_holds(string fixture, int flags)
    {
        if (Fixture.Read(fixture) is not { } bytes)
        {
            return;
        }

        Fc3MabClip clip = Fc3MabClip.ParseBank(bytes);
        Assert.Equal(flags, clip.Flags);
        Assert.Equal(MabClip.MaskBones(clip.Masks[MabClip.MaskConstantRotation]).Order(), clip.ConstantRotations().Keys.Order());
        Assert.Equal(MabClip.MaskBones(clip.Masks[MabClip.MaskConstantTranslation]).Order(), clip.ConstantTranslations().Keys.Order());
        Fc3Track keyed = clip.KeyframeTracks()!;
        Assert.Equal(MabClip.MaskBones(clip.Masks[MabClip.MaskKeyframeRotation]), keyed.Bones.Keys);
        Assert.All(keyed.Bones.Values, keys => Assert.Equal(keys.Select(key => key.Frame).Order(), keys.Select(key => key.Frame)));
        Assert.All(keyed.Bones.Values, keys => Assert.InRange(keys[^1].Frame, 0, keyed.LastFrame));
    }

    /// <summary>
    /// A wrong group or translation size still decodes to plausible numbers; what it cannot do is end
    /// where the next section starts.
    /// </summary>
    [Theory]
    [InlineData(Leopard)]
    [InlineData(Tapir)]
    [InlineData(Shoal)]
    public void Keyframes_and_translations_end_where_the_next_section_starts(string fixture)
    {
        if (Fixture.Read(fixture) is not { } bytes)
        {
            return;
        }

        Fc3MabClip clip = Fc3MabClip.ParseBank(bytes);
        int clipBase = Fc3MabClip.FileHeader;
        int Next(int slot) => clip.Sections.Where(offset => offset > clip.Sections[slot]).DefaultIfEmpty(bytes.Length - clipBase).Min();

        int keyed = clip.Sections[MabClip.SectionKeyframeRotation];
        int groups = (BinaryPrimitives.ReadUInt16LittleEndian(bytes.AsSpan(clipBase + keyed + 2)) >> MabClip.GroupShift) + 1;
        int keyedEnd = BinaryPrimitives.ReadInt32LittleEndian(bytes.AsSpan(clipBase + keyed + MabClip.TrackHeader + (groups * 4)));
        Assert.InRange(Next(MabClip.SectionKeyframeRotation) - keyed - keyedEnd, 0, 15);

        foreach ((int slot, Fc3Track? track, bool packed) in new[]
        {
            (MabClip.SectionAnimatedTranslation, clip.TranslationTracks(), (clip.Flags & Fc3MabClip.FlagPackedBones) != 0),
            (MabClip.SectionRootTranslation, clip.RootTranslation(), (clip.Flags & Fc3MabClip.FlagPackedTrajectory) != 0),
        })
        {
            if (track is null)
            {
                continue;
            }
            int end = MabClip.TrackHeader + ((track.LastFrame + 1) * track.Bones.Count * (packed ? 6 : MabClip.Vec3Bytes));
            Assert.InRange(Next(slot) - clip.Sections[slot] - end, 0, 31);
        }
    }

    [Theory]
    [InlineData(Leopard)]
    [InlineData(Tapir)]
    public void Converts_to_a_Far_Cry_2_bank_holding_the_same_pose(string fixture)
    {
        if (Fixture.Read(fixture) is not { } bytes)
        {
            return;
        }

        Fc3MabClip source = Fc3MabClip.ParseBank(bytes);
        MabFile bank = MabFile.Parse(Fc3MabConverter.ToFc2Bank(bytes));

        Assert.Single(bank.Clips());
        Assert.Equal(source.Duration, bank.Duration);
        Assert.Equal((int)Math.Round(source.Duration * Fc3MabConverter.Rate), bank.Timing()!.Value.LastFrame);
        Assert.Equal(Fc3MabConverter.Rate, bank.Timing()!.Value.Rate);
        foreach (int mask in Enumerable.Range(0, MabClip.MaskCount))
        {
            Assert.Equal(MabClip.MaskBones(source.Masks[mask]), MabClip.MaskBones(bank.Masks[mask]));
        }

        foreach ((int bone, float[] rotation) in source.ConstantRotations())
        {
            AssertSameRotation(rotation, bank.ConstantRotations()[bone]);
        }
        foreach ((int bone, float[] offset) in source.ConstantTranslations())
        {
            Assert.Equal(offset, bank.ConstantTranslations()[bone]);
        }

        // Frame 0 and the end of the clip land on a stored key in both rates.
        Fc3Track keyed = source.KeyframeTracks()!;
        Dictionary<int, List<(int Frame, float[]? Rotation)>> converted = bank.KeyframeTracks();
        foreach ((int bone, List<(int Frame, float[] Value)> keys) in keyed.Bones)
        {
            AssertSameRotation(keys[0].Value, converted[bone][0].Rotation!);
        }
        if (source.RootTranslation() is { } root)
        {
            Assert.Equal(root.Bones[0][^1].Value, bank.RootTranslation()[^1].Value!, new ToleranceComparer(1e-4f));
        }
    }

    private static void AssertSameRotation(float[] expected, float[] actual)
        => Assert.InRange(Math.Abs(expected.Zip(actual, (a, b) => a * b).Sum()), 0.9999f, 1.0001f);

    private sealed class ToleranceComparer(float tolerance) : IEqualityComparer<float>
    {
        public bool Equals(float x, float y) => Math.Abs(x - y) <= tolerance;

        public int GetHashCode(float value) => 0;
    }
}
