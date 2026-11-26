using System.Buffers.Binary;

namespace JackAll.Tools.Mab;

/// <summary>A decoded run of frames at one rate: bone id to its value at each stored frame.</summary>
public sealed record Fc3Track(float Rate, int LastFrame, Dictionary<int, List<(int Frame, float[] Value)>> Bones);

/// <summary>
/// The first clip of a Far Cry 3 bank (version 0x61), decoded into the track forms
/// <see cref="MabEncoder"/> writes.
/// </summary>
/// <remarks>
/// Far Cry 2's layout with 256-bit bone masks, a float rate in every section header, and translations
/// a flag packs into 16 bits; docs/docs/file-formats/mab.md#far-cry-3s-banks.
/// </remarks>
public sealed class Fc3MabClip
{
    public const ushort Version = 0x61;
    public const uint Xbox360Version = 0x60;
    public const int FileHeader = 16;
    public const int ClipHeader = 0xE0;
    public const int MaskWords = 8;

    /// <summary>Flag bit: bone translations are three s16 each, in units of <see cref="PackedUnit"/>.</summary>
    public const byte FlagPackedBones = 1;

    /// <summary>Flag bit: the trajectory translation is packed the same way.</summary>
    public const byte FlagPackedTrajectory = 2;

    public const float PackedUnit = 1.0f / 16384.0f;

    private const int MasksAt = 0x04;
    private const int ReferenceAt = 0x90;
    private const int LoopAt = 0xA0;
    internal const int FlagsAt = 0xB3;
    internal const int DurationAt = 0xB4;
    internal const int SectionsAt = 0xB8;
    internal const int PackedVec3Bytes = 6;

    private readonly byte[] _clip;

    private Fc3MabClip(byte[] clip)
    {
        if (clip.Length < ClipHeader || !clip.AsSpan(FlagsAt - 3, 3).SequenceEqual("AnD"u8))
        {
            throw new InvalidDataException("Missing AnD clip tag.");
        }
        _clip = clip;
        SkeletonHash = BinaryPrimitives.ReadUInt32LittleEndian(clip);
        Masks = [.. Enumerable.Range(0, MabClip.MaskCount).Select(mask => Enumerable.Range(0, MaskWords)
            .Select(word => BinaryPrimitives.ReadUInt32LittleEndian(clip.AsSpan(MasksAt + (((mask * MaskWords) + word) * 4))))
            .ToArray())];
        ReferenceRotation = Floats(ReferenceAt, 4);
        LoopRotation = Floats(LoopAt, 4);
        Flags = clip[FlagsAt];
        Duration = BinaryPrimitives.ReadSingleLittleEndian(clip.AsSpan(DurationAt));
        Sections = [.. Enumerable.Range(0, MabClip.SectionCount)
            .Select(slot => BinaryPrimitives.ReadInt32LittleEndian(clip.AsSpan(SectionsAt + (slot * 4))))];
    }

    /// <summary>The same in every clip of one rig.</summary>
    public uint SkeletonHash { get; }

    public uint[][] Masks { get; }

    public float[] ReferenceRotation { get; }

    public float[] LoopRotation { get; }

    public byte Flags { get; }

    public float Duration { get; }

    /// <summary>Section offsets from the clip's base, in Far Cry 2's slot order.</summary>
    public int[] Sections { get; }

    public static bool IsFc3Bank(ReadOnlySpan<byte> data)
        => data.Length >= FileHeader + ClipHeader
           && (BinaryPrimitives.ReadUInt16LittleEndian(data) == Version || IsXbox360Bank(data));

    /// <summary>The Xbox 360 builds' bank: version 0x60, big-endian, otherwise the PC layout.</summary>
    public static bool IsXbox360Bank(ReadOnlySpan<byte> data) => BinaryPrimitives.ReadUInt32BigEndian(data) == Xbox360Version;

    public static Fc3MabClip ParseBank(byte[] data)
        => IsFc3Bank(data)
            ? new Fc3MabClip((IsXbox360Bank(data) ? Fc3MabBigEndian.ToLittleEndian(data) : data)[FileHeader..])
            : throw new InvalidDataException("Not a Far Cry 3 .mab (version 0x61, or 0x60 from the Xbox 360).");

    public Dictionary<int, float[]> ConstantRotations()
        => Constant(MabClip.SectionConstantRotation, MabClip.MaskConstantRotation, MabClip.QuatBytes, MabClip.ReadQuaternion);

    public Dictionary<int, float[]> ConstantTranslations()
        => Constant(MabClip.SectionConstantTranslation, MabClip.MaskConstantTranslation, BoneVec3Bytes, BoneVec3);

    /// <summary>
    /// Bone id to its keys, out of Far Cry 2's sparse groups of eight frames. A section with no tracks
    /// is its header alone.
    /// </summary>
    public Fc3Track? KeyframeTracks()
    {
        if (Header(MabClip.SectionKeyframeRotation) is not { } header)
        {
            return null;
        }
        List<int> bones = MabClip.MaskBones(Masks[MabClip.MaskKeyframeRotation]);
        if (header.Tracks != bones.Count)
        {
            throw new InvalidDataException($"{header.Tracks} keyed tracks for {bones.Count} bones in the mask.");
        }

        Dictionary<int, List<(int, float[])>> keys = bones.ToDictionary(bone => bone, _ => new List<(int, float[])>());
        int at = header.At;
        int groups = bones.Count == 0 ? 0 : (header.LastFrame >> MabClip.GroupShift) + 1;
        for (int group = 0; group < groups; group++)
        {
            int start = at + BinaryPrimitives.ReadInt32LittleEndian(_clip.AsSpan(at + MabClip.TrackHeader + (group * 4)));
            int presence = start + (bones.Count * MabClip.QuatBytes);
            int cursor = presence + ((bones.Count + 1) & ~1);
            int first = group << MabClip.GroupShift;
            for (int slot = 0; slot < bones.Count; slot++)
            {
                keys[bones[slot]].Add((first, Rotation(start + (slot * MabClip.QuatBytes))));
                for (int bit = 0; bit < MabClip.GroupFrames - 1; bit++)
                {
                    if (((_clip[presence + slot] >> bit) & 1) != 0)
                    {
                        keys[bones[slot]].Add((first + bit + 1, Rotation(cursor)));
                        cursor += MabClip.QuatBytes;
                    }
                }
            }
        }
        return new Fc3Track(header.Rate, header.LastFrame, keys);
    }

    /// <summary>Bone id to its offset on every frame, stored frame-major.</summary>
    public Fc3Track? TranslationTracks()
        => Dense(MabClip.SectionAnimatedTranslation, MabClip.MaskBones(Masks[MabClip.MaskAnimatedTranslation]), BoneVec3Bytes, BoneVec3);

    /// <summary>The trajectory the clip carries the actor along, as bone 0.</summary>
    public Fc3Track? RootTranslation()
        => (Flags & FlagPackedTrajectory) != 0
            ? Dense(MabClip.SectionRootTranslation, [0], PackedVec3Bytes, PackedVec3)
            : Dense(MabClip.SectionRootTranslation, [0], MabClip.Vec3Bytes, FloatVec3);

    /// <summary>The heading that trajectory is turned to, as bone 0.</summary>
    public Fc3Track? RootRotation()
        => Dense(MabClip.SectionRootRotation, [0], MabClip.QuatBytes, (_, at) => Rotation(at));

    private int BoneVec3Bytes => (Flags & FlagPackedBones) != 0 ? PackedVec3Bytes : MabClip.Vec3Bytes;

    private float[] BoneVec3(byte[] clip, int at) => (Flags & FlagPackedBones) != 0 ? PackedVec3(clip, at) : FloatVec3(clip, at);

    /// <summary>A section's (start, track count, last frame, rate), or null when the slot is unused.</summary>
    private (int At, int Tracks, int LastFrame, float Rate)? Header(int slot)
    {
        int at = Sections[slot];
        if (at <= 0 || at + MabClip.TrackHeader > _clip.Length)
        {
            return null;
        }
        return (at, BinaryPrimitives.ReadUInt16LittleEndian(_clip.AsSpan(at)),
            BinaryPrimitives.ReadUInt16LittleEndian(_clip.AsSpan(at + 2)),
            BinaryPrimitives.ReadSingleLittleEndian(_clip.AsSpan(at + 4)));
    }

    private Dictionary<int, float[]> Constant(int slot, int mask, int stride, Func<byte[], int, float[]?> read)
    {
        if (Header(slot) is not { } header)
        {
            return [];
        }
        List<int> bones = MabClip.MaskBones(Masks[mask]);
        Dictionary<int, float[]> values = [];
        for (int index = 0; index < bones.Count && index < header.Tracks; index++)
        {
            if (read(_clip, header.At + MabClip.TrackHeader + (index * stride)) is { } value)
            {
                values[bones[index]] = value;
            }
        }
        return values;
    }

    private Fc3Track? Dense(int slot, List<int> bones, int stride, Func<byte[], int, float[]> read)
    {
        if (Header(slot) is not { } header || bones.Count == 0 || header.Tracks == 0)
        {
            return null;
        }
        if (header.Tracks != bones.Count)
        {
            throw new InvalidDataException($"Section {slot} holds {header.Tracks} tracks for {bones.Count} bones.");
        }

        Dictionary<int, List<(int, float[])>> values = bones.ToDictionary(bone => bone, _ => new List<(int, float[])>());
        for (int frame = 0; frame <= header.LastFrame; frame++)
        {
            int at = header.At + MabClip.TrackHeader + (frame * bones.Count * stride);
            for (int index = 0; index < bones.Count; index++)
            {
                values[bones[index]].Add((frame, read(_clip, at + (index * stride))));
            }
        }
        return new Fc3Track(header.Rate, header.LastFrame, values);
    }

    private float[] Rotation(int at)
        => MabClip.ReadQuaternion(_clip, at) ?? throw new InvalidDataException($"No rotation at clip offset 0x{at:X}.");

    private float[] Floats(int at, int count)
        => [.. Enumerable.Range(0, count).Select(index => BinaryPrimitives.ReadSingleLittleEndian(_clip.AsSpan(at + (index * 4))))];

    private static float[] FloatVec3(byte[] clip, int at)
        => [.. Enumerable.Range(0, 3).Select(index => BinaryPrimitives.ReadSingleLittleEndian(clip.AsSpan(at + (index * 4))))];

    private static float[] PackedVec3(byte[] clip, int at)
        => [.. Enumerable.Range(0, 3).Select(index => BinaryPrimitives.ReadInt16LittleEndian(clip.AsSpan(at + (index * 2))) * PackedUnit)];
}
