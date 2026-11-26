using System.Buffers.Binary;
using JackAll.Core.Format;

namespace JackAll.Tools.Hkx;

/// <summary>
/// Makes a Far Cry 2 <c>.hkx</c> of a Far Cry 3 one: each object rebuilt in its Havok 5.5 class from the
/// 2010 object, member by member name. See docs/docs/file-formats/hkx.md.
/// </summary>
/// <remarks>
/// A member the 2010 class lacks takes its value from the template's first object of the same class, a Far
/// Cry 2 file of the same kind, as do the members whose Far Cry 3 values mean something else to Far Cry 2.
/// Enum values go across by item name, since Havok renumbered some. An object of a class Far Cry 2 does not
/// register is dropped, with a root variant that held it.
/// </remarks>
public static class HkxFromFc3
{
    private static readonly HavokClasses Fc2 = HavokClasses.Default, Fc3 = HavokClasses.FarCry3;

    /// <summary>Collision layers, quality types and flags, which the two games number apart.</summary>
    private static readonly HashSet<string> FromTemplate =
    [
        "collidable.broadPhaseHandle.collisionFilterInfo",
        "collidable.broadPhaseHandle.objectQualityType",
        "collidable.forceCollideOntoPpu",
        "motion.savedQualityTypeIndex",
    ];

    /// <summary>Members Havok 2010 renamed, by their 5.5 path.</summary>
    private static readonly Dictionary<string, string> Renamed = new()
    {
        ["atoms.ragdollMotors.targetFrameAinB"] = "atoms.ragdollMotors.target_bRca",
        ["processContactCallbackDelay"] = "contactPointCallbackDelay",
    };

    public static HkxFile Convert(HkxFile fc3, HkxFile template)
    {
        var converter = new Converter(template);
        HkxObject root = converter.Object(fc3.Root) ?? throw new InvalidDataException($"Far Cry 2 cannot load a root {fc3.Root.Class.Name}.");
        DropEmptyVariants(root);
        return new HkxFile
        {
            Prefix = template.Prefix,
            UserTag = template.UserTag,
            ClassNames = [],
            Types = new HkxRawSection([], 0, 0, 0),
            Root = root,
        };
    }

    private static void DropEmptyVariants(HkxObject root)
    {
        for (int i = root.Count("namedVariants") - 1; i >= 0; i--)
        {
            if (root.GetPointer($"namedVariants[{i}].variant") is null)
            {
                root.RemoveAt("namedVariants", i);
            }
        }
    }

    private sealed class Converter(HkxFile template)
    {
        private readonly Dictionary<HkxObject, HkxObject?> _done = [];
        private readonly Dictionary<string, HkxObject> _templates = template.Objects()
            .GroupBy(o => o.Class.Name).ToDictionary(g => g.Key, g => g.First());

        public HkxObject? Object(HkxObject source)
        {
            if (_done.TryGetValue(source, out HkxObject? done))
            {
                return done;
            }
            if (!Fc2.Contains(source.Class.Name))
            {
                return _done[source] = null;
            }
            HkxObject o = New(Fc2[source.Class.Name]);
            _done[source] = o;
            Struct(o, 0, o.Class, source, 0, source.Class, _templates.GetValueOrDefault(o.Class.Name));
            return o;
        }

        private static HkxObject New(HkClass c)
        {
            var o = new HkxObject(c, new byte[c.Size]);
            HkxEdit.Blank(o, 0, c);
            return o;
        }

        // `template`, an object of the target class, fills what the source lacks; null inside an array.
        private void Struct(HkxBlock dst, int dstAt, HkClass dstClass, HkxBlock src, int srcAt, HkClass srcClass, HkxObject? template)
        {
            foreach (HkSlot slot in Fc2.Slots(dstClass).Where(s => !s.Member.Ignored))
            {
                HkSlot? from = Fc3.Slot(srcClass, Renamed.GetValueOrDefault(slot.Path, slot.Path));
                if (from is null || FromTemplate.Contains(slot.Path))
                {
                    if (template is not null && IsValue(slot.Member.Type))
                    {
                        template.Bytes.AsSpan(slot.Offset, slot.Size).CopyTo(dst.Bytes.AsSpan(dstAt + slot.Offset));
                    }
                    continue;
                }
                Value(dst, dstAt + slot.Offset, slot.Member, src, srcAt + from.Offset, from.Member, $"{dstClass.Name}.{slot.Path}");
            }
        }

        private void Value(HkxBlock dst, int at, HkMember to, HkxBlock src, int from, HkMember of, string path)
        {
            switch (to.Type)
            {
                case HkType.Pointer when of.Type == HkType.Pointer:
                    if (src.Refs.GetValueOrDefault(from) is HkxPointer p && Object(p.Target) is { } target)
                    {
                        dst.Refs[at] = new HkxPointer(target);
                    }
                    break;
                case HkType.CString when of.Type is HkType.CString or HkType.StringPtr:
                    if (src.Refs.GetValueOrDefault(from) is HkxData text)
                    {
                        dst.Refs[at] = HkxData.FromText(text.Text);
                    }
                    break;
                // Havok 2010 keeps a variant's object and drops its class.
                case HkType.Variant when of.Type is HkType.Variant or HkType.Pointer:
                    if (src.Refs.GetValueOrDefault(from) is HkxPointer v && Object(v.Target) is { } held)
                    {
                        dst.Refs[at] = new HkxPointer(held);
                        dst.Refs[at + 4] = new HkxVariantClass(null);
                    }
                    break;
                case HkType.Array or HkType.SimpleArray when of.Type is HkType.Array or HkType.SimpleArray:
                    Array(dst, at, to, src, from, of, path);
                    break;
                case HkType.Enum or HkType.Flags when of.Type is HkType.Enum or HkType.Flags:
                    int value = HkxEdit.Integer(src.Bytes.AsSpan(from), of.Subtype);
                    HkxEdit.WriteInteger(dst.Bytes.AsSpan(at), to.Subtype, to.Type == HkType.Enum ? MapEnum(value, of.Enum, to.Enum, path) : value);
                    break;
                case HkType.Real when of.Type == HkType.Half:
                    // hkHalf keeps a float's top 16 bits.
                    BinaryPrimitives.WriteInt32LittleEndian(dst.Bytes.AsSpan(at), BinaryPrimitives.ReadUInt16LittleEndian(src.Bytes.AsSpan(from)) << 16);
                    break;
                case var type when IsValue(type) && IsValue(of.Type):
                    int size = Fc2.SizeOf(type, to.Subtype, to.Class), ofSize = Fc3.SizeOf(of.Type, of.Subtype, of.Class);
                    if (size == ofSize)
                    {
                        src.Bytes.AsSpan(from, size).CopyTo(dst.Bytes.AsSpan(at));
                    }
                    else if (IsInteger(type) && IsInteger(of.Type))
                    {
                        HkxEdit.WriteInteger(dst.Bytes.AsSpan(at), type, HkxEdit.Integer(src.Bytes.AsSpan(from), of.Type));
                    }
                    else
                    {
                        throw new NotSupportedException($"{path}: no conversion from a {ofSize}-byte {of.Type} to a {size}-byte {type}.");
                    }
                    break;
                default:
                    throw new NotSupportedException($"{path}: no conversion from {of.Type} to {to.Type}.");
            }
        }

        private void Array(HkxBlock dst, int at, HkMember to, HkxBlock src, int from, HkMember of, string path)
        {
            int count = ByteCursor.I32(src.Bytes, from + 4);
            HkxBlock? elements = null;
            if (count > 0 && HkxEdit.Elements(src, from) is { } source)
            {
                HkMember toElement = to.Element, ofElement = of.Element;
                int size = Fc2.SizeOf(toElement.Type, HkType.Void, toElement.Class);
                int ofSize = Fc3.SizeOf(ofElement.Type, HkType.Void, ofElement.Class);
                elements = new HkxBlock(new byte[count * size]);
                for (int i = 0; i < count; i++)
                {
                    Element(elements, i * size, toElement, source, i * ofSize, ofElement, $"{path}[{i}]");
                }
            }
            HkxEdit.Resize(dst, at, new HkSlot(path, 0, 12, to), elements, elements is null ? 0 : count);
        }

        private void Element(HkxBlock dst, int at, HkMember to, HkxBlock src, int from, HkMember of, string path)
        {
            if (to.Type == HkType.Struct && of.Type == HkType.Struct)
            {
                Struct(dst, at, Fc2[to.Class!], src, from, Fc3[of.Class!], null);
            }
            else if (to.Type == HkType.Pointer && of.Type == HkType.Struct)
            {
                // Far Cry 3 holds these inline, Far Cry 2 as objects of their own, as a skeleton's bones.
                HkxObject o = New(Fc2[to.Class!]);
                Struct(o, 0, o.Class, src, from, Fc3[of.Class!], _templates.GetValueOrDefault(o.Class.Name));
                dst.Refs[at] = new HkxPointer(o);
            }
            else
            {
                Value(dst, at, to, src, from, of, path);
            }
        }
    }

    private static int MapEnum(int value, HkEnum? from, HkEnum? to, string path)
    {
        if (from is null || to is null)
        {
            return value;
        }
        string name = from.Items.FirstOrDefault(i => i.Value == value).Name
            ?? throw new InvalidDataException($"{path}: {value} is no {from.Name}.");
        return to.Items.FirstOrDefault(i => i.Name == name) is { Name: not null } item ? item.Value
            : throw new NotSupportedException($"{path}: Far Cry 2's {to.Name} has no {name}.");
    }

    private static bool IsValue(HkType type) => type is not (HkType.Pointer or HkType.CString or HkType.StringPtr
        or HkType.Variant or HkType.Array or HkType.SimpleArray or HkType.FunctionPointer or HkType.Struct
        or HkType.InplaceArray or HkType.HomogeneousArray or HkType.Zero or HkType.Void);

    private static bool IsInteger(HkType type) => type is HkType.Bool or HkType.Char or HkType.Int8 or HkType.UInt8
        or HkType.Int16 or HkType.UInt16 or HkType.Int32 or HkType.UInt32 or HkType.ULong;
}
