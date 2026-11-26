using JackAll.Tools.Hkx;

namespace JackAll.Tests;

/// <summary>
/// A Far Cry 3 ragdoll becomes a Far Cry 2 one that Far Cry 2's reader and writer take as their own, with
/// the values the two Havok versions disagree on brought across by meaning.
/// </summary>
public sealed class HkxFromFc3Tests
{
    // The rabid dog, the hyena's donor: capsules and a sphere offset by a translate shape, both joint kinds, motors.
    private const string Dog = "Hkx/Fc3/rdog_01_ragdoll.hkx";

    // A chain of hinges with no ragdoll joints and no motors.
    private const string Snake = "Hkx/Fc3/snake_01_ragdoll.hkx";

    // The dog's ragdoll as the Xbox 360 prototype stores it, a big-endian packfile.
    private const string XboxDog = "Hkx/Fc3/Xbox360/rdog_01_ragdoll.hkx";

    private const string Goat = "Hkx/goat_ragdoll.hkx";

    // Havok 5.5's number for it; Havok 2010 writes 3.
    private const int BoxInertia = 4;

    [Fact]
    [Trait("Category", "RequiresFixture")]
    public void Fixtures_are_present() => Fixture.AssertPresent(Dog, Snake, XboxDog, Goat);

    [Fact]
    public void An_Xbox_360_ragdoll_converts_to_the_same_file_as_the_PC_one()
    {
        if (Convert(Dog) is not { } pc || Convert(XboxDog) is not { } xbox)
        {
            return;
        }

        Assert.Equal(pc.Converted.Write(), xbox.Converted.Write());
    }

    [Theory]
    [InlineData(Dog, 17, 16)]
    [InlineData(Snake, 8, 7)]
    public void Converts_to_a_ragdoll_Far_Cry_2_reads_and_writes_as_its_own(string fixture, int bodies, int constraints)
    {
        if (Convert(fixture) is not { } pair)
        {
            return;
        }

        byte[] written = pair.Converted.Write();
        HkxFile reread = HkxFile.Parse(written);
        Assert.Equal(written, reread.Write());

        HkxObject ragdoll = reread.Objects().Single(o => o.Class.Name == "hkaRagdollInstance");
        Assert.Equal(bodies, ragdoll.Count("rigidBodies"));
        Assert.Equal(constraints, ragdoll.Count("constraints"));
        Assert.All(ragdoll.GetPointer("skeleton")!.GetPointers("bones"),
            bone => Assert.StartsWith("Ragdoll_", bone!.GetString("name")));
        Assert.DoesNotContain(reread.Objects(), o => o.Class.Name == "hkMemoryResourceContainer");
        // The goat's five: animation container, physics data, ragdoll instance and two skeleton mappers.
        Assert.Equal(5, reread.Root.Count("namedVariants"));
    }

    [Fact]
    public void Brings_enums_across_by_name_and_collision_layers_from_the_template()
    {
        if (Convert(Dog) is not { } pair)
        {
            return;
        }

        List<HkxObject> bodies = [.. pair.Converted.Objects().Where(o => o.Class.Name == "hkpRigidBody")];
        Assert.Equal(15, bodies.Count(b => b.GetInt("motion.type") == BoxInertia));

        int layer = pair.Goat.Objects().First(o => o.Class.Name == "hkpRigidBody").GetInt("collidable.broadPhaseHandle.collisionFilterInfo");
        Assert.All(bodies, b => Assert.Equal(layer, b.GetInt("collidable.broadPhaseHandle.collisionFilterInfo")));
    }

    private static (HkxFile Converted, HkxFile Goat)? Convert(string fixture)
    {
        if (Fixture.Read(fixture) is not { } fc3 || Fixture.Read(Goat) is not { } goat)
        {
            return null;
        }
        HkxFile template = HkxFile.Parse(goat);
        return (HkxFromFc3.Convert(HkxFile.ParseFarCry3(fc3), template), template);
    }
}
