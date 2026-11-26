using JackAll.Tools.Spk;

namespace JackAll.Tests;

/// <summary>
/// A Far Cry 3 sound bank's samples decode exactly: every one to the frame count its descriptor gives,
/// which <see cref="Fc3SpkBank.Decode"/> checks.
/// </summary>
public sealed class Fc3SpkTests
{
    // The rabid dog's attacks: one event, a random container, five mono 22,050 Hz IMA-ADPCM snarls.
    private const string DogAttacks = "Spk/Fc3/0016dcc3.spk";
    private const uint Snarls = 0x001A42A1;

    [Fact]
    [Trait("Category", "RequiresFixture")]
    public void Fixtures_are_present() => Fixture.AssertPresent(DogAttacks);

    [Fact]
    public void Decodes_a_random_containers_samples_to_their_descriptors_length()
    {
        if (Fixture.Read(DogAttacks) is not { } data)
        {
            return;
        }

        Fc3SpkBank bank = Fc3SpkBank.Parse(data);
        IReadOnlyList<uint> samples = bank.Samples(Snarls);
        Assert.Equal([0x001A423Cu, 0x001A423Du, 0x001A423Eu, 0x001A423Fu, 0x001A4240u], samples);
        Assert.Equal(samples, bank.Samples());
        Assert.All(samples.Select(bank.Decode), s => Assert.Equal((1, 22050), (s.Channels, s.SampleRate)));
        Assert.Equal(23607, bank.Decode(0x001A423C).Samples.Length);
    }
}
