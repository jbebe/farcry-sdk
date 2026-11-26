using System.Buffers.Binary;

namespace JackAll.Tools.Mab;

/// <summary>
/// An Xbox 360 Far Cry 3 bank (version 0x60, big-endian) as the PC's 0x61: the headers and the bone and
/// trajectory sections swapped field by field; the tags and events <see cref="Fc3MabClip"/> drops are not.
/// </summary>
internal static class Fc3MabBigEndian
{
    private const int FileHeader = Fc3MabClip.FileHeader;

    public static byte[] ToLittleEndian(byte[] bank)
    {
        byte[] b = (byte[])bank.Clone();
        BinaryPrimitives.WriteUInt32LittleEndian(b, Fc3MabClip.Version);
        Swap(b, 4, 4);
        // The clip header is words but for the "AnD" tag and the flags byte before the duration.
        Words(b, FileHeader, FileHeader + Fc3MabClip.FlagsAt - 3);
        Words(b, FileHeader + Fc3MabClip.DurationAt, FileHeader + Fc3MabClip.ClipHeader);

        byte flags = b[FileHeader + Fc3MabClip.FlagsAt];
        int bone = (flags & Fc3MabClip.FlagPackedBones) != 0 ? Fc3MabClip.PackedVec3Bytes : MabClip.Vec3Bytes;
        int root = (flags & Fc3MabClip.FlagPackedTrajectory) != 0 ? Fc3MabClip.PackedVec3Bytes : MabClip.Vec3Bytes;
        for (int slot = 0; slot < MabClip.SectionCount; slot++)
        {
            int offset = BinaryPrimitives.ReadInt32LittleEndian(b.AsSpan(FileHeader + Fc3MabClip.SectionsAt + (slot * 4)));
            int at = FileHeader + offset;
            if (offset <= 0 || at + MabClip.TrackHeader > b.Length || slot > MabClip.SectionAnimatedTranslation)
            {
                continue;
            }
            Swap(b, at, 2);
            Swap(b, at + 2, 2);
            Swap(b, at + 4, 4);
            int tracks = BinaryPrimitives.ReadUInt16LittleEndian(b.AsSpan(at));
            int frames = BinaryPrimitives.ReadUInt16LittleEndian(b.AsSpan(at + 2)) + 1;
            int data = at + MabClip.TrackHeader;
            switch (slot)
            {
                case MabClip.SectionRootTranslation:
                    Values(b, data, frames, root);
                    break;
                case MabClip.SectionRootRotation:
                    Values(b, data, frames, MabClip.QuatBytes);
                    break;
                case MabClip.SectionConstantRotation:
                    Values(b, data, tracks, MabClip.QuatBytes);
                    break;
                case MabClip.SectionKeyframeRotation:
                    Keyframes(b, at, tracks, tracks == 0 ? 0 : ((frames - 1) >> MabClip.GroupShift) + 1);
                    break;
                case MabClip.SectionConstantTranslation:
                    Values(b, data, tracks, bone);
                    break;
                case MabClip.SectionAnimatedTranslation:
                    Values(b, data, frames * tracks, bone);
                    break;
            }
        }
        return b;
    }

    // Each group: an offset word in the table, the first frame's rotations, a byte of key bits per track
    // padded to even, then the keyed rotations.
    private static void Keyframes(byte[] b, int at, int tracks, int groups)
    {
        for (int group = 0; group < groups; group++)
        {
            int entry = at + MabClip.TrackHeader + (group * 4);
            Swap(b, entry, 4);
            int start = at + BinaryPrimitives.ReadInt32LittleEndian(b.AsSpan(entry));
            int presence = start + (tracks * MabClip.QuatBytes);
            int keys = 0;
            for (int slot = 0; slot < tracks; slot++)
            {
                keys += int.PopCount(b[presence + slot] & ((1 << (MabClip.GroupFrames - 1)) - 1));
            }
            Values(b, start, tracks, MabClip.QuatBytes);
            Values(b, presence + ((tracks + 1) & ~1), keys, MabClip.QuatBytes);
        }
    }

    // `count` values of `size` bytes: 6 is three 16-bit numbers, 12 three floats.
    private static void Values(byte[] b, int at, int count, int size)
    {
        int width = size == MabClip.Vec3Bytes ? 4 : 2;
        for (int i = 0; i < count * size; i += width)
        {
            Swap(b, at + i, width);
        }
    }

    private static void Words(byte[] b, int from, int to)
    {
        for (int at = from; at < to; at += 4)
        {
            Swap(b, at, 4);
        }
    }

    private static void Swap(byte[] b, int at, int size) => b.AsSpan(at, size).Reverse();
}
