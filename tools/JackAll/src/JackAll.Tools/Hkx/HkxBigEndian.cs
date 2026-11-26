using System.Buffers.Binary;
using JackAll.Core.Format;

namespace JackAll.Tools.Hkx;

/// <summary>
/// An Xbox 360 build's big-endian Havok packfile as the PC's: header words, fixups and scalar members
/// swapped by the class layouts; pointers, which the fixups replace, stay. docs/docs/file-formats/hkx.md.
/// </summary>
internal static class HkxBigEndian
{
    private const int PrefixSize = 16, SectionHeaderSize = 0x30, LittleEndianByte = 17;

    /// <summary>Whether a Dunia <c>.hkx</c>'s packfile says it is big-endian.</summary>
    public static bool Is(ReadOnlySpan<byte> file) => file.Length > PrefixSize + LittleEndianByte && file[PrefixSize + LittleEndianByte] == 0;

    public static byte[] ToLittleEndian(ReadOnlySpan<byte> file, HavokClasses classes)
    {
        byte[] bytes = file.ToArray();
        Span<byte> h = bytes.AsSpan(PrefixSize);
        foreach (int at in (int[])[8, 12, 0x14, 0x18, 0x1C, 0x20, 0x24, 0x38])
        {
            Swap(h, at, 4);
        }
        Swap(h, 0x3C, 2);
        Swap(h, 0x3E, 2);
        h[LittleEndianByte] = 1;

        Dictionary<int, string> nameAt = [];
        for (int i = 0; i < ByteCursor.I32(h, 0x14); i++)
        {
            int header = 0x40 + i * SectionHeaderSize;
            for (int at = header + 20; at < header + SectionHeaderSize; at += 4)
            {
                Swap(h, at, 4);
            }
            int start = ByteCursor.I32(h, header + 20);
            switch (HkxFile.CString(h.Slice(header, 20)))
            {
                case "__classnames__":
                    ReadNames(h.Slice(start, ByteCursor.I32(h, header + 24)), nameAt);
                    break;
                case "__data__":
                    SwapData(h, start, header, nameAt, classes);
                    break;
            }
        }
        return bytes;
    }

    // Each entry is a class signature, a marker byte and the class name; the signature is a word.
    private static void ReadNames(Span<byte> body, Dictionary<int, string> nameAt)
    {
        for (int i = 0; i + 5 < body.Length && body[i + 4] == 9;)
        {
            Swap(body, i, 4);
            string name = HkxFile.CString(body[(i + 5)..]);
            nameAt[i + 5] = name;
            i += 5 + name.Length + 1;
        }
    }

    private static void SwapData(Span<byte> h, int start, int header, Dictionary<int, string> nameAt, HavokClasses classes)
    {
        int local = ByteCursor.I32(h, header + 24), global = ByteCursor.I32(h, header + 28);
        int virt = ByteCursor.I32(h, header + 32), end = ByteCursor.I32(h, header + 44);
        for (int at = start + local; at + 4 <= start + end; at += 4)
        {
            Swap(h, at, 4);
        }

        Dictionary<int, int> locals = [];
        for (int at = start + local; at + 8 <= start + global; at += 8)
        {
            if (ByteCursor.U32(h, at) != uint.MaxValue)
            {
                locals[ByteCursor.I32(h, at)] = ByteCursor.I32(h, at + 4);
            }
        }
        Span<byte> data = h.Slice(start, local);
        for (int at = start + virt; at + 12 <= start + ByteCursor.I32(h, header + 36); at += 12)
        {
            if (ByteCursor.U32(h, at) != uint.MaxValue)
            {
                SwapStruct(data, ByteCursor.I32(h, at), classes[nameAt[ByteCursor.I32(h, at + 8)]], locals, classes);
            }
        }
    }

    private static void SwapStruct(Span<byte> data, int at, HkClass c, Dictionary<int, int> locals, HavokClasses classes)
    {
        foreach (HkSlot slot in classes.Slots(c))
        {
            SwapValue(data, at + slot.Offset, slot.Member.Type, slot.Member.Subtype, slot.Member.Class, locals, classes);
        }
    }

    private static void SwapValue(Span<byte> data, int at, HkType type, HkType subtype, string? className,
        Dictionary<int, int> locals, HavokClasses classes)
    {
        switch (type)
        {
            case HkType.Int16 or HkType.UInt16 or HkType.Half:
                Swap(data, at, 2);
                break;
            case HkType.Int32 or HkType.UInt32 or HkType.Real or HkType.ULong:
                Swap(data, at, 4);
                break;
            case HkType.Int64 or HkType.UInt64:
                Swap(data, at, 8);
                break;
            case HkType.Vector4 or HkType.Quaternion or HkType.Matrix3 or HkType.Rotation or HkType.QsTransform
                or HkType.Matrix4 or HkType.Transform:
                for (int i = 0; i < classes.SizeOf(type, subtype, className); i += 4)
                {
                    Swap(data, at + i, 4);
                }
                break;
            case HkType.Enum or HkType.Flags:
                SwapValue(data, at, subtype, HkType.Void, null, locals, classes);
                break;
            case HkType.Struct:
                SwapStruct(data, at, classes[className!], locals, classes);
                break;
            case HkType.Array or HkType.SimpleArray:
                Swap(data, at + 4, 4);
                if (type == HkType.Array)
                {
                    Swap(data, at + 8, 4);
                }
                int count = ByteCursor.I32(data, at + 4);
                if (count > 0 && locals.TryGetValue(at, out int elements))
                {
                    int size = classes.SizeOf(subtype, HkType.Void, className);
                    for (int i = 0; i < count; i++)
                    {
                        SwapValue(data, elements + i * size, subtype, HkType.Void, className, locals, classes);
                    }
                }
                break;
            case HkType.InplaceArray or HkType.HomogeneousArray:
                throw new NotSupportedException($"A big-endian {type} at 0x{at:X}.");
        }
    }

    private static void Swap(Span<byte> span, int at, int size) => span.Slice(at, size).Reverse();
}
