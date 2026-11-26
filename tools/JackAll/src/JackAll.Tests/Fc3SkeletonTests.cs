using JackAll.Tools.Mab;
using JackAll.Tools.Skeleton;

namespace JackAll.Tests;

/// <summary>
/// A Far Cry 3 rig becomes a Far Cry 2 one that keeps every bone where it was, so its clips still
/// address the right bones.
/// </summary>
public sealed class Fc3SkeletonTests
{
    // A 47-bone cat rooted at Pelvis, the rig of the leopard clip fixture.
    private const string Leopard = "Skeleton/Fc3/leopard/pelvis_ref.skeleton";

    // The rabid dog, the hyena's donor: 41 bones.
    private const string Dog = "Skeleton/Fc3/rabid_dog/pelvis_ref.skeleton";

    // The dog's rig as the Xbox 360 prototype stores it, big-endian.
    private const string XboxDog = "Skeleton/Fc3/Xbox360/rabid_dog/pelvis_ref.skeleton";

    private const string LeopardClip = "Mab/Fc3/leopard_fulb_sneakcycle_+000fw_nowep.mab";

    [Fact]
    [Trait("Category", "RequiresFixture")]
    public void Fixtures_are_present() => Fixture.AssertPresent(Leopard, Dog, XboxDog, LeopardClip);

    [Fact]
    public void An_Xbox_360_rig_converts_to_the_same_rig_as_the_PC_one()
    {
        if (Fixture.Read(XboxDog) is not { } xbox || Fixture.Read(Dog) is not { } pc)
        {
            return;
        }

        Assert.Equal(SkeletonFile.FromFc3(pc).Write(), SkeletonFile.FromFc3(xbox).Write());
    }

    [Theory]
    [InlineData(Leopard, 47, "Pelvis")]
    [InlineData(Dog, 41, "Pelvis")]
    public void Converts_to_a_Far_Cry_2_rig_that_reads_back(string fixture, int bones, string root)
    {
        if (Fixture.Read(fixture) is not { } bytes)
        {
            return;
        }

        SkeletonFile converted = SkeletonFile.FromFc3(bytes);
        SkeletonFile reread = SkeletonFile.Parse(converted.Write());

        Assert.Equal(bones, reread.Bones.Count);
        Assert.Equal(SkeletonFile.FileVersionDefault, reread.FileVersion);
        Assert.Equal(converted.Bones.Select(bone => bone.Name), reread.Bones.Select(bone => bone.Name));
        Assert.Equal(Enumerable.Range(0, bones).Select(id => (ushort)id), reread.Bones.Select(bone => bone.Id));
        Assert.Equal(root, reread.Bones[0].Name);
        Assert.Equal([(ushort)0], reread.TranslationBoneIds);
        Assert.All(reread.Bones.Skip(1), bone => Assert.True(bone.Parent < bone.Id, $"{bone.Name} hangs off a later bone."));
        Assert.All(reread.Bones, bone => Assert.InRange(bone.ChildToParent.Sum(c => c * c), 0.999f, 1.001f));
    }

    [Fact]
    public void A_converted_clip_addresses_only_bones_of_its_converted_rig()
    {
        if (Fixture.Read(Leopard) is not { } rigBytes || Fixture.Read(LeopardClip) is not { } clipBytes)
        {
            return;
        }

        SkeletonFile rig = SkeletonFile.FromFc3(rigBytes);
        MabFile clip = MabFile.Parse(Fc3MabConverter.ToFc2Bank(clipBytes));
        Assert.All(clip.BoneIds(), bone => Assert.InRange(bone, 0, rig.Bones.Count - 1));
        Assert.Equal(rig.Bones.Count, clip.BoneIds().Count);
    }
}
