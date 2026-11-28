using System.Text.RegularExpressions;
using JackAll.Core.Format.Fcb;
using JackAll.Core.Format.Move;
using JackAll.Core.Mods;

namespace JackAll.Tests;

/// <summary>
/// A weapon's or species' set copied onto a new value ships as its own branch fragments, each naming
/// the value it follows, and two such copies build together. See docs/docs/file-formats/move.md.
/// </summary>
public sealed class MoveCopiedSetTests
{
    private const int Weapon = MoveWeapons.EquippedWeaponChannel;
    private const int Species = MoveUnits.AnimalSpeciesChannel;
    private const int Map = 9;
    private const int Goat = 4;

    private static readonly MoveContainerSplitter Splitter = MoveContainerSplitter.Instance;

    [Theory]
    [InlineData(Weapon, Map, 44)]
    [InlineData(Species, Goat, 7)]
    public void A_copied_set_ships_only_its_own_branches(int channel, int donor, int target)
    {
        if (Fixture.Read(MoveStateIndexTests.Manager) is not { } retail) return;
        byte[] copied = Copy(retail, channel, donor, target);

        Dictionary<string, string> branches = NewBranches(copied, retail);

        Assert.NotEmpty(branches);
        Assert.All(branches.Values, xml => Assert.Contains($"channel=\"{channel}\" value=\"{target}\" after=\"", xml, StringComparison.Ordinal));
        Assert.Equal(copied, Splitter.Apply(retail, branches));

        // The states holding the copies read as retail's, so no mod has to ship them.
        IContainerTree mine = Splitter.Open(copied);
        IContainerTree vanilla = Splitter.Open(retail);
        foreach (string state in branches.Values.Select(StateIdOf).Distinct())
        {
            Assert.Equal(vanilla.Extract(state), mine.ExtractOver(state, vanilla));
        }
    }

    /// <summary>Two mods copying one set onto different values share no fragment, and their copies
    /// land in value order whichever was made first.</summary>
    [Fact]
    public void Two_copies_of_one_set_build_together()
    {
        if (Fixture.Read(MoveStateIndexTests.Manager) is not { } retail) return;
        Dictionary<string, string> first = NewBranches(Copy(retail, Weapon, Map, 44), retail);
        Dictionary<string, string> second = NewBranches(Copy(retail, Weapon, Map, 45), retail);
        Assert.Empty(first.Keys.Intersect(second.Keys));

        byte[] both = Splitter.Apply(retail, first.Concat(second).ToDictionary());

        Assert.Equal(Copy(Copy(retail, Weapon, Map, 44), Weapon, Map, 45), both);
        Assert.Equal(Copy(Copy(retail, Weapon, Map, 45), Weapon, Map, 44), both);
    }

    [Fact]
    public void Copying_a_set_moves_no_other_objects_address()
    {
        if (Fixture.Read(MoveStateIndexTests.Manager) is not { } retail) return;
        MoveFile file = MoveCodec.Load(retail);
        MoveStateIndex before = MoveStateIndex.Build(file);
        Dictionary<MoveObject, MoveAddress?> addresses = file.Objects.ToDictionary(o => o, before.AddressOf);

        MoveChannelClone.Clone(file, Weapon, Map, 44, new Dictionary<uint, uint>());
        MoveStateIndex after = MoveStateIndex.Build(file);

        Assert.All(addresses, entry => Assert.Equal(entry.Value, after.AddressOf(entry.Key)));
    }

    [Fact]
    public void A_new_branch_without_after_is_refused()
    {
        if (Fixture.Read(MoveStateIndexTests.Manager) is not { } retail) return;
        (string id, string xml) = NewBranches(Copy(retail, Weapon, Map, 44), retail).First();

        InvalidDataException error = Assert.Throws<InvalidDataException>(() => Splitter.Apply(
            retail, new Dictionary<string, string> { [id] = Regex.Replace(xml, " after=\"\\d+\"", "") }));

        Assert.Contains("after attribute", error.Message, StringComparison.Ordinal);
    }

    [Fact]
    public void A_new_branch_that_is_not_where_a_copy_goes_is_not_exported()
    {
        if (Fixture.Read(MoveStateIndexTests.Manager) is not { } retail) return;
        MoveFile file = MoveCodec.Load(Copy(retail, Weapon, Map, 44));
        MoveStateIndex index = MoveStateIndex.Build(file);
        MoveObject copy = file.Objects.First(o => MoveUnits.PinOf(o) == (Weapon, 44));
        MoveObject owner = index.OwnerOf(copy)!;
        int at = owner.Ops.FindIndex(op => op.Target == copy);
        MoveOp moved = owner.Ops[at];
        owner.Ops.RemoveAt(at);
        owner.Ops.Insert(owner.Ops.FindIndex(op => op.Kind == MoveOpKind.PointerNew), moved);

        InvalidDataException error = Assert.Throws<InvalidDataException>(() => NewBranches(MoveCodec.Save(file), retail));

        Assert.Contains("does not sit where a copy", error.Message, StringComparison.Ordinal);
    }

    /// <summary>
    /// A state written over retail carries no marker for another mod's copy; built on a graph that
    /// already holds the copy, the copy stays where it was - the Animations tab saving over a mod.
    /// </summary>
    [Fact]
    public void A_state_written_over_retail_keeps_a_copy_it_has_no_marker_for()
    {
        if (Fixture.Read(MoveStateIndexTests.Manager) is not { } retail) return;
        byte[] copied = Copy(retail, Weapon, Map, 44);
        string host = StateIdOf(NewBranches(copied, retail).Values.First());
        IContainerTree tree = Splitter.Open(copied);

        string state = tree.ExtractOver(host, Splitter.Open(retail))!;

        Assert.NotEqual(tree.Extract(host), state);
        Assert.Equal(copied, Splitter.Apply(copied, new Dictionary<string, string> { [host] = state }));
    }

    private static byte[] Copy(byte[] graph, int channel, int donor, int target)
    {
        MoveFile file = MoveCodec.Load(graph);
        MoveChannelClone.Clone(file, channel, donor, target, new Dictionary<uint, uint>());
        return MoveCodec.Save(file);
    }

    /// <summary>The fragments of the branches <paramref name="graph"/> has and retail lacks.</summary>
    private static Dictionary<string, string> NewBranches(byte[] graph, byte[] retail)
    {
        IContainerTree mine = Splitter.Open(graph);
        IContainerTree vanilla = Splitter.Open(retail);
        HashSet<string> existing = new(vanilla.List().Select(r => r.Id), FcbFragments.IdComparer);
        return mine.List().Where(r => !existing.Contains(r.Id)).ToDictionary(r => r.Id, r => mine.ExtractOver(r.Id, vanilla)!);
    }

    private static string StateIdOf(string branchXml)
        => MoveContainerSplitter.IdOf(new MoveUnit(uint.Parse(Regex.Match(branchXml, "state=\"(\\d+)\"").Groups[1].Value), 0, null));
}
