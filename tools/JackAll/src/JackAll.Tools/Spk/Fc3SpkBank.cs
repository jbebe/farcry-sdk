using System.Buffers.Binary;
using JackAll.Tools.Audio;

namespace JackAll.Tools.Spk;

/// <summary>One Far Cry 3 sample decoded: interleaved 16-bit PCM, its channel count and rate.</summary>
public sealed record Fc3Sample(uint Id, short[] Samples, int Channels, int SampleRate);

/// <summary>
/// A Far Cry 3 <c>.spk</c> sound bank, read only: version 4, records with no preamble words, and its own
/// descriptor layout. See docs/docs/engine-internals/far-cry-3-animals.md#animal-sounds.
/// </summary>
/// <remarks>
/// Far Cry 3's IMA-ADPCM stream is Far Cry 2's at version 6, its header eight zero bytes longer, so a
/// sample decodes exactly once its header is cut back to version 5.
/// </remarks>
public sealed class Fc3SpkBank
{
    private const uint Magic = 0x53504B04;
    private const int Core = 40, TypeOffset = 0x20;
    private const uint DescriptorType = 0x20000000;

    // Descriptor words after the core.
    private const int KindWord = 1, AudioWord = 14, CountWord = 14, RateWord = 23, FramesWord = 25, FirstChildWord = 37;
    private const int ChildStride = 4;
    private const uint SampleKind = 1, RandomKind = 4;
    private const byte StreamVersion = 6;
    private const int StreamHeaderExtra = 8;

    private readonly Dictionary<uint, byte[]> _records;

    private Fc3SpkBank(Dictionary<uint, byte[]> records) => _records = records;

    public IReadOnlyCollection<uint> Ids => _records.Keys;

    public static Fc3SpkBank Parse(byte[] data)
    {
        if (data.Length < 8 || BinaryPrimitives.ReadUInt32LittleEndian(data) != Magic)
        {
            throw new InvalidDataException("Not a Far Cry 3 .spk: no version 4 header.");
        }
        int count = BinaryPrimitives.ReadInt32LittleEndian(data.AsSpan(4));
        int at = 8 + count * 4;
        var records = new Dictionary<uint, byte[]>(count);
        for (int i = 0; i < count; i++)
        {
            uint id = BinaryPrimitives.ReadUInt32LittleEndian(data.AsSpan(8 + i * 4));
            int size = BinaryPrimitives.ReadInt32LittleEndian(data.AsSpan(at));
            records[id] = data.AsSpan(at + 4, size).ToArray();
            at = (at + 4 + size + 3) & ~3;
        }
        return new Fc3SpkBank(records);
    }

    /// <summary>The samples a random container picks from, or every sample in the bank.</summary>
    public IReadOnlyList<uint> Samples(uint? container = null)
    {
        if (container is not { } id)
        {
            return [.. _records.Keys.Where(r => Descriptor(r) is { } w && w[KindWord] == SampleKind)];
        }
        uint[] words = Descriptor(id) is { } d && d[KindWord] == RandomKind
            ? d : throw new InvalidDataException($"0x{id:x8} is no random container.");
        return [.. Enumerable.Range(0, (int)words[CountWord]).Select(i => words[FirstChildWord + i * ChildStride])];
    }

    /// <summary>A sample's audio, decoded.</summary>
    public Fc3Sample Decode(uint sample)
    {
        uint[] words = Descriptor(sample) is { } d && d[KindWord] == SampleKind
            ? d : throw new InvalidDataException($"0x{sample:x8} is no sample.");
        byte[] stream = _records[words[AudioWord]][Core..];
        if (stream[0] != StreamVersion)
        {
            throw new InvalidDataException($"0x{sample:x8}: IMA-ADPCM version {stream[0]}, not {StreamVersion}.");
        }
        byte[] fc2 = [.. stream.AsSpan(0, ImaAdpcm.HeaderSize), .. stream.AsSpan(ImaAdpcm.HeaderSize + StreamHeaderExtra)];
        fc2[0] = ImaAdpcm.ExpectedVersion;
        ImaAdpcm.DecodedAudio audio = ImaAdpcm.Decode(fc2);
        if (audio.Samples.Length / audio.Channels != words[FramesWord])
        {
            throw new InvalidDataException(
                $"0x{sample:x8}: {audio.Samples.Length / audio.Channels} frames decoded, the descriptor gives {words[FramesWord]}.");
        }
        return new Fc3Sample(sample, audio.Samples, audio.Channels, (int)words[RateWord]);
    }

    private uint[]? Descriptor(uint id)
    {
        byte[] payload = _records[id];
        if (payload.Length < Core || BinaryPrimitives.ReadUInt32LittleEndian(payload.AsSpan(TypeOffset)) != DescriptorType)
        {
            return null;
        }
        uint[] words = new uint[(payload.Length - Core) / 4];
        for (int i = 0; i < words.Length; i++)
        {
            words[i] = BinaryPrimitives.ReadUInt32LittleEndian(payload.AsSpan(Core + i * 4));
        }
        return words;
    }
}
