using JackAll.Core.Format.Move;

namespace JackAll.Tests;

/// <summary>
/// Cloning an animal species' movement branches onto a new species value, as Wildlife Overhaul gives
/// each new animal its own clips. Retail <c>movemgr.bin</c> pins the goat (4) to 6 branches on
/// AnimalSpecies (27), playing 16 clips.
/// </summary>
public sealed class MoveChannelCloneTests
{
    private const int AnimalSpecies = 27;
    private const int Goat = 4;
    private const int NewSpecies = 7;

    [Fact]
    public void Copies_the_donor_species_branches_with_their_clips_remapped()
    {
        if (Fixture.Read(MoveStateIndexTests.Manager) is not { } graph) return;

        MoveChannelCloneResult probe = MoveChannelClone.Clone(MoveCodec.Load(graph), AnimalSpecies, Goat, NewSpecies, new Dictionary<uint, uint>());
        Assert.Equal(6, probe.Branches);
        Assert.Equal(16, probe.Unmapped.Count);

        Dictionary<uint, uint> clips = probe.Unmapped.ToDictionary(hash => hash, hash => ~hash);
        MoveFile file = MoveCodec.Load(graph);
        MoveChannelCloneResult result = MoveChannelClone.Clone(file, AnimalSpecies, Goat, NewSpecies, clips);
        Assert.Empty(result.Unmapped);

        MoveFile reread = MoveCodec.Load(MoveCodec.Save(file));
        IReadOnlyDictionary<uint, int> references = MoveWeapons.AllClipReferences(reread);
        Assert.All(clips, pair => Assert.Equal(references[pair.Key], references[pair.Value]));
        Assert.Throws<MoveFormatException>(
            () => MoveChannelClone.Clone(reread, AnimalSpecies, Goat, NewSpecies, clips));
    }
}
