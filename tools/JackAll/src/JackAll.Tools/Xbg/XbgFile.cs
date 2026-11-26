using System.Buffers.Binary;
using System.Numerics;
using System.Text.RegularExpressions;
using JackAll.Core.Format;
using JackAll.Core.Format.Fcb;

namespace JackAll.Tools.Xbg;

/// <summary>An EDON node: a skinning bone, or the pivot a rigid part is modelled on.</summary>
public sealed class XbgNode
{
    public required string Name { get; set; }

    public required uint NameHash { get; set; }

    public required uint FirstChild { get; set; }

    public required uint NextSibling { get; set; }

    public required uint Parent { get; set; }

    public required float[] Rotation { get; init; }

    public required float[] Translation { get; init; }

    public required float[] Scale { get; init; }

    public required int SkinIndex { get; set; }

    public required float Weight { get; set; }

    public required float Extent { get; set; }
}

/// <summary>One LOD's vertex block: its format, its stride, and how many vertices it holds.</summary>
public sealed class XbgVertexBuffer
{
    public required uint Flags { get; init; }

    public required uint Stride { get; init; }

    public required uint VertexCount { get; set; }

    public required uint Offset { get; set; }
}

/// <summary>
/// Where one cluster's triangles live: which buffer, and where in the indices.
/// </summary>
/// <remarks>
/// <see cref="Part"/> indexes <see cref="XbgFile.Parts"/> and <see cref="Cluster"/> the cluster
/// inside it, which is how a draw call is paired with its material and bone palette. The three
/// trailing words are the cluster's last vertex index and its byte offset into the LOD's whole
/// vertex block, both derived from the layout.
/// </remarks>
public sealed class XbgSubmeshRef
{
    public required uint Buffer { get; init; }

    public required uint Part { get; init; }

    public required uint Cluster { get; init; }

    public required uint IndexOffset { get; set; }

    public required uint[] Trailing { get; set; }
}

public sealed class XbgLod
{
    public required float Distance { get; init; }

    public required List<XbgVertexBuffer> VertexBuffers { get; init; }

    public required List<XbgSubmeshRef> Submeshes { get; init; }

    public required byte[] VertexData { get; set; }

    public required byte[] IndexData { get; set; }
}

/// <summary>
/// One drawable block: material slot, counts, and its 48-slot bone palette.
/// </summary>
/// <remarks>
/// The face count is stored twice and the index count is three times it, so all three are derived
/// on write - editing one of them cannot desync the rest.
/// </remarks>
public sealed class XbgCluster
{
    public required ushort MaterialIndex { get; init; }

    public required ushort FaceCount { get; set; }

    public required ushort Stride { get; set; }

    public required ushort VertexCount { get; set; }

    public required ushort Flags { get; init; }

    public required short[] Palette { get; init; }

    public bool IsSkinned => (Flags & XbgFile.BoneWeights) != 0;
}

/// <summary>
/// A named (part, damage state, LOD) group and the clusters drawing it.
/// </summary>
/// <remarks>
/// <see cref="Bounds"/> is a bounding sphere then an axis-aligned box: centre, radius, min, max.
/// The box matches the part's own vertices in every shipped part; the sphere is fitted tighter than
/// the box allows, so refitting cannot reproduce it. <see cref="Lod"/> matches the name's
/// <c>_LOD&lt;n&gt;</c> suffix in all of them.
/// </remarks>
public sealed class XbgPart
{
    public required string Name { get; set; }

    public required float LodMetric { get; init; }

    public required float[] Bounds { get; set; }

    public required int Lod { get; set; }

    public required uint Reserved { get; set; }

    public List<XbgCluster> Clusters { get; } = [];
}

/// <summary>
/// A DIKS entry: a part, by name hash, and the node that places it.
/// </summary>
/// <remarks>
/// The entry's own position in the table is stored alongside and regenerated on write, so only
/// these two fields carry information.
/// </remarks>
public sealed class XbgPartRef
{
    public required uint NameHash { get; set; }

    public required uint Node { get; init; }
}

/// <summary>Chunk identity, the header word nothing interprets, and any opaque body.</summary>
public sealed class XbgChunk
{
    public required string Tag { get; init; }

    public required uint Word0 { get; set; }

    public byte[] Raw { get; set; } = [];
}

/// <summary>
/// Reader and writer for `.xbg`, the Dunia mesh container - and for `.xbm`, which is the same
/// container carrying a material instead of geometry.
/// </summary>
/// <remarks>
/// Layout is documented in docs/docs/file-formats/xbm-xbg.md. Tags are stored reversed, so EDON in
/// the file is NODE to the engine.
/// <para>
/// Two things every parser written from the community material gets wrong. A chunk header is
/// <b>20 bytes and its payload is addressed backwards</b>, at
/// <c>chunkStart + chunkSize - payloadSize</c>; DNKS is the only chunk with a sub-chunk, which is
/// why its own payload sits at the end rather than at a fixed offset. And alignment padding is a
/// <b>descending byte counter</b>, not zeros - a zero-filled file still loads but no longer matches
/// byte for byte.
/// </para>
/// <para>
/// <see cref="XbgModel"/> flattens this into per-(LOD, part, material) triangle lists for anything
/// that only wants to draw the thing.
/// </para>
/// </remarks>
public sealed partial class XbgFile
{
    public const uint VersionFc2 = 0x0006002A;
    public const uint VersionFc3 = 0x00030034;
    public const int ChunkHeader = 20;

    /// <summary>A Far Cry 3 part-ref entry carries a third word, zero in every animal mesh.</summary>
    private const int Fc3PartRefExtra = 4;

    /// <summary>A Far Cry 3 cluster follows its palette with two 16-slot tables: vertex and index counts.</summary>
    private const int Fc3ClusterExtra = 64;

    private const int Fc3Footer = 12;
    private static ReadOnlySpan<byte> TagFc3Footer => "ATEM"u8;
    public const int NodeRecord = 0x44;
    public const int PaletteSlots = 48;
    public const short EmptySlot = -1;
    public const uint NoNode = 0xFFFFFFFF;

    /// <summary>A DIKS entry names the node that places its part, or this when none does.</summary>
    public const uint NoPlacement = 0xFFFF;

    /// <summary>
    /// Vertex component flags, as the engine turns them into a vertex declaration. Bits 0x20, 0x400
    /// and those above 0x2000 add nothing.
    /// </summary>
    public const uint PosFloat = 0x0001;
    public const uint PosInt16 = 0x0002;
    public const uint Uv0Float = 0x0004;
    public const uint Uv0 = 0x0008;
    public const uint BoneWeights = 0x0010;
    public const uint Normal = 0x0040;
    public const uint Colour = 0x0080;
    public const uint Tangent = 0x0100;
    public const uint Binormal = 0x0200;
    public const uint Uv1 = 0x0800;
    public const uint Uv2 = 0x1000;
    public const uint Uv3 = 0x2000;

    private static readonly (uint Bit, string Name)[] ExtraUvs = [(Uv1, "uv1"), (Uv2, "uv2"), (Uv3, "uv3")];

    private static readonly (uint Bit, string Name, int Size)[] Components =
    [
        (BoneWeights, "bone_wts", 8), (Normal, "normal", 4), (Colour, "color", 4),
        (Tangent, "tangent", 4), (Binormal, "binormal", 4),
    ];

    /// <summary>
    /// Where each component sits inside one vertex, and the stride the flags imply.
    /// </summary>
    /// <remarks>
    /// The position is float3 under 0x1, else int16x4 under 0x2, and is reported as <c>pos</c> either
    /// way. Texcoord 0 is float2 under 0x4, else short2 under 0x8, and only the short2 form carries
    /// texcoords 1 to 3. Every shipped buffer stores int16 positions and short2 texcoords.
    /// </remarks>
    public static (List<(string Name, int Offset, int Size)> Layout, int Stride) VertexLayout(uint flags)
    {
        List<(string, int, int)> layout = [];
        int cursor = 0;
        void Add(string name, int size)
        {
            layout.Add((name, cursor, size));
            cursor += size;
        }

        if ((flags & PosFloat) != 0)
        {
            Add("pos", 12);
        }
        else if ((flags & PosInt16) != 0)
        {
            Add("pos", 8);
        }

        if ((flags & Uv0Float) != 0)
        {
            Add("uv0_float", 8);
        }
        else if ((flags & Uv0) != 0)
        {
            Add("uv0", 4);
            foreach ((_, string name) in ExtraUvs.Where(uv => (flags & uv.Bit) != 0))
            {
                Add(name, 4);
            }
        }

        foreach ((_, string name, int size) in Components.Where(c => (flags & c.Bit) != 0))
        {
            Add(name, size);
        }
        return (layout, cursor);
    }

    /// <summary>header_words[3] holds the byte count from <see cref="SizeOrigin"/> to end of file.</summary>
    public const int SizeField = 20;
    public const int SizeOrigin = 12;

    /// <summary>The second word of DOL\0, constant across every shipped mesh.</summary>
    public const uint LodWord1 = 98;

    public const string TagNode = "EDON";
    public const string TagBindMatrices = "MB2O";
    public const string TagMaterials = "LTMR";
    public const string TagPartRefs = "DIKS";
    public const string TagParts = "DNKS";
    public const string TagLods = "SDOL";
    public const string TagBox = "XOBB";
    public const string TagSphere = "HPSB";
    public const string TagLod = "DOL\0";
    public const string TagPosCompress = "PMCP";
    public const string TagUvCompress = "PMCU";
    public const string TagClusters = "SULC";
    public const string TagMaterialBody = "LTMD";

    /// <summary>Far Cry 3's skeleton-present flag, which Far Cry 2 does not have.</summary>
    public const string TagSkeletonFlag = "LEKS";

    private static ReadOnlySpan<byte> Magic => "HSEM"u8;

    public uint Version { get; set; } = VersionFc2;

    public uint[] HeaderWords { get; set; } = new uint[5];

    public List<XbgChunk> Chunks { get; } = [];

    public List<XbgNode> Nodes { get; } = [];

    public List<float[]> BindMatrices { get; } = [];

    public List<string> Materials { get; set; } = [];

    public uint? MaterialWord { get; set; }

    public List<XbgPartRef> PartRefs { get; } = [];

    public List<XbgLod> Lods { get; } = [];

    public List<XbgPart> Parts { get; } = [];

    public uint ClusterWord0 { get; set; }

    public float[] Box { get; set; } = [];

    public float[] Sphere { get; set; } = [];

    public uint[] LodWords { get; set; } = [];

    public float[] PosCompress { get; set; } = [];

    public float[] UvCompress { get; set; } = [];

    public float PosScale => PosCompress[1];

    private bool _fc3;

    private bool _bigEndian;

    public static XbgFile Parse(byte[] data) => Read(data, fc3: false);

    /// <summary>
    /// A Far Cry 3 mesh (version 52.3) as a Far Cry 2 one.
    /// </summary>
    /// <remarks>
    /// The two share every chunk layout but three: Far Cry 3 adds a skeleton flag chunk, a third word
    /// on each part ref and 32 count words on each cluster, all dropped here. A node's last float is
    /// set to the model sphere's radius squared, as in Far Cry 2. The material paths stay Far Cry 3's
    /// until the caller replaces them.
    /// </remarks>
    public static XbgFile FromFc3(byte[] data)
    {
        XbgFile self = Read(data, fc3: true);
        self.Chunks.RemoveAll(chunk => chunk.Tag == TagSkeletonFlag);
        self.Version = VersionFc2;
        self._fc3 = false;
        foreach (XbgNode node in self.Nodes)
        {
            node.Extent = self.Sphere[3] * self.Sphere[3];
        }
        return self;
    }

    private static XbgFile Read(byte[] data, bool fc3)
    {
        if (!ByteCursor.Matches(data, 0, Magic))
        {
            throw new InvalidDataException("Not an .xbg file.");
        }

        var self = new XbgFile { _fc3 = fc3 };
        var r = new ByteCursor(data) { Position = 4 };
        self.Version = r.ReadU32();
        if ((self.Version == VersionFc3) != fc3)
        {
            throw new InvalidDataException(fc3
                ? $"Not a Far Cry 3 mesh (version 0x{self.Version:X})."
                : "A Far Cry 3 mesh: convert it with FromFc3.");
        }
        // Past the version, the Xbox 360 build stores every word big-endian and its tags reversed.
        uint count = new ByteCursor(data) { Position = 28 }.ReadU32();
        self._bigEndian = count is 0 or > 256 && BinaryPrimitives.ReverseEndianness(count) is > 0 and <= 256;
        if (self._bigEndian && !fc3)
        {
            throw new InvalidDataException("A big-endian Far Cry 2 mesh, from a console build, is not supported.");
        }
        r.BigEndian = self._bigEndian;
        self.HeaderWords = r.ReadU32Array(5);
        uint chunkCount = r.ReadU32();

        int pos = 32;
        for (uint i = 0; i < chunkCount; i++)
        {
            string tag = self.Tag(data, pos);
            ByteCursor header = self.Cursor(data, pos + 4);
            uint word0 = header.ReadU32();
            int size = (int)header.ReadU32();
            int payloadSize = (int)header.ReadU32();
            uint subCount = header.ReadU32();
            if (size < ChunkHeader)
            {
                throw new InvalidDataException($"Chunk '{tag}' at {pos} has size {size}.");
            }

            var chunk = new XbgChunk { Tag = tag, Word0 = word0 };
            self.ReadChunk(data, chunk, pos, size, pos + size - payloadSize, subCount);
            self.Chunks.Add(chunk);
            pos += size;
        }

        // Far Cry 3 closes the file with an empty 'ATEM' footer on a 4-byte boundary: its tag, its own
        // offset and a zero, written the same in the Xbox 360 build.
        int footer = (pos + 3) & ~3;
        if (fc3 && data.Length - footer == Fc3Footer && ByteCursor.Matches(data, footer, TagFc3Footer))
        {
            pos = data.Length;
        }
        if (pos != data.Length)
        {
            throw new InvalidDataException($"Trailing bytes: consumed {pos} of {data.Length}.");
        }
        return self;
    }

    public byte[] Write()
    {
        var w = new ByteWriter();
        w.WriteRaw(Magic);
        w.WriteU32(Version);
        w.WriteU32Array(HeaderWords);
        w.WriteU32((uint)Chunks.Count);
        foreach (XbgChunk chunk in Chunks)
        {
            WriteChunk(w, chunk);
        }
        w.PatchU32(SizeField, (uint)(w.Length - SizeOrigin));
        return w.ToArray();
    }

    /// <summary>The chunk carrying this tag, or null when the file has none.</summary>
    public XbgChunk? Chunk(string tag)
        => Chunks.FirstOrDefault(chunk => chunk.Tag == tag);

    /// <summary>Each node's world transform, parent applied before child.</summary>
    /// <remarks>
    /// <c>CGeomResource::GenerateMatrices</c> composes scale, then rotation, then translation, and
    /// the scale at a node is live - 121 shipped nodes carry a non-unit one.
    /// </remarks>
    public Matrix4x4[] NodeWorldMatrices()
    {
        var world = new Matrix4x4[Nodes.Count];
        for (int index = 0; index < Nodes.Count; index++)
        {
            XbgNode node = Nodes[index];
            Matrix4x4 local =
                Matrix4x4.CreateScale(node.Scale[0], node.Scale[1], node.Scale[2])
                * Matrix4x4.CreateFromQuaternion(
                    new Quaternion(node.Rotation[0], node.Rotation[1], node.Rotation[2], node.Rotation[3]))
                * Matrix4x4.CreateTranslation(node.Translation[0], node.Translation[1], node.Translation[2]);
            world[index] = node.Parent < (uint)index ? local * world[node.Parent] : local;
        }
        return world;
    }

    /// <summary>
    /// The node placing the part named <paramref name="fullName"/>, or null when none does.
    /// </summary>
    /// <remarks>
    /// DIKS names it outright, keyed by the CRC32 of the part's exact-case name. Matching part
    /// names against node names instead disagrees on 291 shipped parts and is wrong on all of them,
    /// because some meshes have a node whose own name ends in <c>_LOD0</c>.
    /// </remarks>
    public int? PartNode(string fullName)
    {
        uint wanted = FcbClassDefinitions.Crc32Ascii(fullName);
        foreach (XbgPartRef reference in PartRefs)
        {
            if (reference.NameHash == wanted)
            {
                return reference.Node == NoPlacement || reference.Node >= Nodes.Count
                    ? null
                    : (int)reference.Node;
            }
        }
        return null;
    }

    /// <summary>
    /// Where a part sits in model space.
    /// </summary>
    /// <remarks>
    /// A rigid part is modelled around its own pivot, so skipping this piles every wheel, door and
    /// magazine at the origin. A part DIKS gives no node - every skinned one, and any rigid one
    /// already modelled in place - sits in the root's space instead, which is what lifts a character
    /// off the floor.
    /// </remarks>
    public Matrix4x4? PartPlacement(string fullName, Matrix4x4[]? world = null)
    {
        world ??= NodeWorldMatrices();
        if (world.Length == 0)
        {
            return null;
        }
        int? node = PartNode(fullName);
        return node is null ? world[0] : world[node.Value];
    }

    /// <summary>
    /// Recompute every field the container derives from its own content, so a model assembled from
    /// decoded data alone writes a valid file.
    /// </summary>
    /// <remarks>
    /// This is what lets a mesh be authored rather than edited in place - and so lets one gain a
    /// part or an LOD instead of being transplanted into whatever a donor happened to have. Every
    /// shipped mesh survives it: decode one, blank these fields, derive them back, and the bytes
    /// return, 3,133 of 3,133.
    /// <para>
    /// Two fields are not derivable and have to be carried: <c>HeaderWords[0]</c>, and the trailing
    /// word on the material list, which is zero on all but nineteen grass meshes with nothing to say
    /// which. Geometry is derived separately, by <see cref="XbgGeometry.WriteLod"/>.
    /// </para>
    /// </remarks>
    public void Derive()
    {
        HeaderWords[1] = 0;
        HeaderWords[2] = 0;
        // Written by Write(), which is the first point the byte count is known.
        HeaderWords[3] = 0;
        HeaderWords[4] = 0;

        for (int index = 0; index < Nodes.Count; index++)
        {
            XbgNode node = Nodes[index];
            // The root carries a zero hash; every other node hashes its own name.
            node.NameHash = index == 0 ? 0 : FcbClassDefinitions.Crc32Ascii(node.Name);
            node.Weight = 1.0f;
        }
        RebuildHierarchy();

        foreach (XbgPart part in Parts)
        {
            part.Lod = LodTier(part.Name, part.Lod);
            part.Reserved = 0;
        }

        // DIKS is one entry per part, in part order, keyed by the part's own name.
        if (PartRefs.Count != Parts.Count)
        {
            throw new InvalidDataException(
                $"{PartRefs.Count} placement entries for {Parts.Count} parts.");
        }
        for (int index = 0; index < Parts.Count; index++)
        {
            PartRefs[index].NameHash = FcbClassDefinitions.Crc32Ascii(Parts[index].Name);
        }

        LodWords = [(uint)Lods.Count, LodWord1];
        ClusterWord0 = 1;
        foreach (XbgChunk chunk in Chunks)
        {
            chunk.Word0 = 1;
        }
    }

    /// <summary>A part's name without every trailing LOD suffix, not just the last: the female civilian
    /// kit names its clothes <c>P_WC_LB_JEANS03_LOD00_LOD0</c>, and entities wear them as <c>P_WC_LB_JEANS03</c>.</summary>
    public static string WithoutLod(string partName) => LodSuffixRegex().Replace(partName, "");

    [GeneratedRegex(@"(_LOD\d+)+$", RegexOptions.IgnoreCase)]
    private static partial Regex LodSuffixRegex();

    /// <summary>The tier a part's <c>_LOD&lt;n&gt;</c> suffix names, which is what its LOD field holds.</summary>
    public static int LodTier(string partName, int fallback = 0)
    {
        int at = partName.LastIndexOf("_LOD", StringComparison.OrdinalIgnoreCase);
        return at >= 0 && int.TryParse(partName[(at + 4)..], out int tier) ? tier : fallback;
    }

    /// <summary>Recompute sibling links and skin indices after nodes have been edited.</summary>
    public void RebuildHierarchy()
    {
        foreach (XbgNode node in Nodes)
        {
            node.FirstChild = NoNode;
            node.NextSibling = NoNode;
        }
        for (int index = Nodes.Count - 1; index >= 0; index--)
        {
            XbgNode node = Nodes[index];
            if (node.Parent < Nodes.Count)
            {
                XbgNode parent = Nodes[(int)node.Parent];
                node.NextSibling = parent.FirstChild;
                parent.FirstChild = (uint)index;
            }
        }
        int skinning = 0;
        foreach (XbgNode node in Nodes)
        {
            if (node.SkinIndex != EmptySlot)
            {
                node.SkinIndex = skinning++;
            }
        }
    }

    /// <summary>LTMR gained a trailing word after mesh version 41.3; FC2 ships 42.6.</summary>
    public static bool HasMaterialWord(uint version)
    {
        uint major = version & 0xFFFF;
        uint minor = version >> 16;
        return major > 0x29 || (major == 0x29 && minor > 3);
    }

    /// <summary>A chunk tag as the PC stores it: reversed, since it is a word.</summary>
    private string Tag(ReadOnlySpan<byte> data, int offset)
    {
        Span<char> chars = stackalloc char[4];
        for (int i = 0; i < 4; i++)
        {
            chars[_bigEndian ? 3 - i : i] = (char)data[offset + i];
        }
        return new string(chars);
    }

    private ByteCursor Cursor(byte[] data, int position) => new(data) { Position = position, BigEndian = _bigEndian };

    private void ReadChunk(byte[] data, XbgChunk chunk, int start, int size, int payload, uint subCount)
    {
        ByteCursor r = Cursor(data, payload);
        switch (chunk.Tag)
        {
            case TagNode:
                for (uint i = r.ReadU32(); i > 0; i--)
                {
                    Nodes.Add(ReadNode(ref r));
                }
                break;
            case TagBindMatrices:
                for (uint i = r.ReadU32(); i > 0; i--)
                {
                    BindMatrices.Add(r.ReadF32Array(16));
                }
                break;
            case TagMaterials:
                uint materialCount = r.ReadU32();
                MaterialWord = HasMaterialWord(Version) ? r.ReadU32() : null;
                Materials = [];
                for (uint i = 0; i < materialCount; i++)
                {
                    Materials.Add(r.ReadCString());
                }
                break;
            case TagPartRefs:
                for (uint i = r.ReadU32(); i > 0; i--)
                {
                    // The hash, then the entry's position and its node, two 16-bit fields.
                    uint hash = r.ReadU32();
                    r.ReadU16();
                    PartRefs.Add(new XbgPartRef { NameHash = hash, Node = r.ReadU16() });
                    r.Position += _fc3 ? Fc3PartRefExtra : 0;
                }
                break;
            case TagLods:
                ReadLods(ref r);
                break;
            case TagParts:
                ReadParts(data, start, payload, subCount);
                break;
            case TagBox:
                Box = r.ReadF32Array(6);
                break;
            case TagSphere:
                Sphere = r.ReadF32Array(4);
                break;
            case TagLod:
                LodWords = r.ReadU32Array(2);
                break;
            case TagPosCompress:
                PosCompress = r.ReadF32Array(2);
                break;
            case TagUvCompress:
                UvCompress = r.ReadF32Array(2);
                break;
            default:
                chunk.Raw = data[(start + ChunkHeader)..(start + size)];
                return;
        }

        if (r.Position > start + size)
        {
            throw new InvalidDataException(
                $"Chunk '{chunk.Tag}' overran by {r.Position - start - size} bytes.");
        }
    }

    /// <summary>DNKS names the parts; its SULC sub-chunk holds their bone clusters.</summary>
    private void ReadParts(byte[] data, int start, int payload, uint subCount)
    {
        if (subCount != 1)
        {
            throw new InvalidDataException($"DNKS with {subCount} sub-chunks.");
        }

        int sub = start + ChunkHeader;
        if (Tag(data, sub) != TagClusters)
        {
            throw new InvalidDataException("DNKS sub-chunk is not SULC.");
        }

        ByteCursor subHeader = Cursor(data, sub + 4);
        ClusterWord0 = subHeader.ReadU32();
        int subSize = (int)subHeader.ReadU32();
        int subPayloadSize = (int)subHeader.ReadU32();

        ByteCursor names = Cursor(data, payload);
        for (uint i = names.ReadU32(); i > 0; i--)
        {
            XbgPart part = ReadPart(ref names);
            // The Xbox 360 marks a part drawn as strips, which the LODs' unrolling makes lists.
            if (_bigEndian)
            {
                part.Reserved = 0;
            }
            Parts.Add(part);
        }

        ByteCursor clusters = Cursor(data, sub + subSize - subPayloadSize);
        foreach (XbgPart part in Parts)
        {
            for (uint i = clusters.ReadU32(); i > 0; i--)
            {
                part.Clusters.Add(ReadCluster(ref clusters));
                clusters.Position += _fc3 ? Fc3ClusterExtra : 0;
            }
        }
    }

    private static XbgPart ReadPart(ref ByteCursor r)
    {
        float lodMetric = r.ReadF32();
        float[] bounds = r.ReadF32Array(10);
        int lod = r.ReadI32();
        uint reserved = r.ReadU32();
        return new XbgPart
        {
            LodMetric = lodMetric,
            Bounds = bounds,
            Lod = lod,
            Reserved = reserved,
            Name = r.ReadCString(),
        };
    }

    // The second word is the face count, or on the Xbox 360 the strip's length.
    private static XbgCluster ReadCluster(ref ByteCursor r)
    {
        ushort[] words = r.ReadU16Array(7);
        return new XbgCluster
        {
            MaterialIndex = words[0],
            FaceCount = words[1],
            Stride = words[4],
            VertexCount = words[5],
            Flags = words[6],
            Palette = r.ReadI16Array(PaletteSlots),
        };
    }

    private static XbgNode ReadNode(ref ByteCursor r)
    {
        int start = r.Position;
        uint[] links = r.ReadU32Array(4);
        var node = new XbgNode
        {
            Name = string.Empty,
            NameHash = links[0],
            FirstChild = links[1],
            NextSibling = links[2],
            Parent = links[3],
            Rotation = r.ReadF32Array(4),
            Translation = r.ReadF32Array(3),
            Scale = r.ReadF32Array(3),
            SkinIndex = r.ReadI32(),
            Weight = r.ReadF32(),
            Extent = r.ReadF32(),
        };
        r.Position = start + NodeRecord;
        node.Name = r.ReadCString();
        return node;
    }

    private void ReadLods(ref ByteCursor r)
    {
        for (uint i = r.ReadU32(); i > 0; i--)
        {
            float distance = r.ReadF32();
            List<XbgVertexBuffer> buffers = [];
            for (uint b = r.ReadU32(); b > 0; b--)
            {
                uint[] words = r.ReadU32Array(4);
                buffers.Add(new XbgVertexBuffer
                {
                    Flags = words[0], Stride = words[1], VertexCount = words[2], Offset = words[3],
                });
            }

            List<XbgSubmeshRef> submeshes = [];
            for (uint s = r.ReadU32(); s > 0; s--)
            {
                uint[] words = r.ReadU32Array(7);
                submeshes.Add(new XbgSubmeshRef
                {
                    Buffer = words[0], Part = words[1], Cluster = words[2],
                    IndexOffset = words[3], Trailing = words[4..],
                });
            }

            int vertexSize = (int)r.ReadU32();
            r.Align(16);
            byte[] vertexData = r.ReadBytes(vertexSize);
            int indexCount = (int)r.ReadU32();
            r.Align(16);
            var lod = new XbgLod
            {
                Distance = distance,
                VertexBuffers = buffers,
                Submeshes = submeshes,
                VertexData = vertexData,
                IndexData = r.ReadBytes(indexCount * 2),
            };
            if (_bigEndian)
            {
                XbgXbox360.ToPc(lod, Parts);
            }
            Lods.Add(lod);
        }
    }

    private void WriteChunk(ByteWriter w, XbgChunk chunk)
    {
        int start = w.Length;
        foreach (char c in chunk.Tag)
        {
            w.WriteU8((byte)c);
        }
        w.WriteU32(chunk.Word0);
        w.WriteU32(0);
        w.WriteU32(0);
        w.WriteU32(0);

        uint subCount = chunk.Tag == TagParts ? 1u : 0u;
        int payload;
        if (chunk.Tag == TagParts)
        {
            WriteClusters(w);
            payload = w.Length;
            w.WriteU32((uint)Parts.Count);
            foreach (XbgPart part in Parts)
            {
                WritePart(w, part);
            }
        }
        else
        {
            payload = w.Length;
            WritePayload(w, chunk);
        }

        w.PatchU32(start + 8, (uint)(w.Length - start));
        w.PatchU32(start + 12, (uint)(w.Length - payload));
        w.PatchU32(start + 16, subCount);
    }

    private void WritePayload(ByteWriter w, XbgChunk chunk)
    {
        switch (chunk.Tag)
        {
            case TagNode:
                w.WriteU32((uint)Nodes.Count);
                foreach (XbgNode node in Nodes)
                {
                    WriteNode(w, node);
                }
                break;
            case TagBindMatrices:
                w.WriteU32((uint)BindMatrices.Count);
                foreach (float[] matrix in BindMatrices)
                {
                    w.WriteF32Array(matrix);
                }
                break;
            case TagMaterials:
                w.WriteU32((uint)Materials.Count);
                if (MaterialWord is { } word)
                {
                    w.WriteU32(word);
                }
                foreach (string name in Materials)
                {
                    w.WriteCString(name);
                }
                break;
            case TagPartRefs:
                w.WriteU32((uint)PartRefs.Count);
                for (int position = 0; position < PartRefs.Count; position++)
                {
                    w.WriteU32(PartRefs[position].NameHash);
                    w.WriteU32((PartRefs[position].Node << 16) | (uint)position);
                }
                break;
            case TagLods:
                WriteLods(w);
                break;
            case TagBox:
                w.WriteF32Array(Box);
                break;
            case TagSphere:
                w.WriteF32Array(Sphere);
                break;
            case TagLod:
                w.WriteU32Array(LodWords);
                break;
            case TagPosCompress:
                w.WriteF32Array(PosCompress);
                break;
            case TagUvCompress:
                w.WriteF32Array(UvCompress);
                break;
            default:
                w.WriteRaw(chunk.Raw);
                break;
        }
    }

    private static void WriteNode(ByteWriter w, XbgNode node)
    {
        w.WriteU32Array([node.NameHash, node.FirstChild, node.NextSibling, node.Parent]);
        w.WriteF32Array(node.Rotation);
        w.WriteF32Array(node.Translation);
        w.WriteF32Array(node.Scale);
        w.WriteI32(node.SkinIndex);
        w.WriteF32(node.Weight);
        w.WriteF32(node.Extent);
        w.WriteCString(node.Name);
    }

    private static void WritePart(ByteWriter w, XbgPart part)
    {
        w.WriteF32(part.LodMetric);
        w.WriteF32Array(part.Bounds);
        w.WriteI32(part.Lod);
        w.WriteU32(part.Reserved);
        w.WriteCString(part.Name);
    }

    private void WriteLods(ByteWriter w)
    {
        w.WriteU32((uint)Lods.Count);
        foreach (XbgLod lod in Lods)
        {
            w.WriteF32(lod.Distance);
            w.WriteU32((uint)lod.VertexBuffers.Count);
            foreach (XbgVertexBuffer buffer in lod.VertexBuffers)
            {
                w.WriteU32Array([buffer.Flags, buffer.Stride, buffer.VertexCount, buffer.Offset]);
            }
            w.WriteU32((uint)lod.Submeshes.Count);
            foreach (XbgSubmeshRef submesh in lod.Submeshes)
            {
                w.WriteU32Array([submesh.Buffer, submesh.Part, submesh.Cluster, submesh.IndexOffset]);
                w.WriteU32Array(submesh.Trailing);
            }
            w.WriteU32((uint)lod.VertexData.Length);
            w.Align(16, AlignFill.DescendingCounter);
            w.WriteRaw(lod.VertexData);
            w.WriteU32((uint)(lod.IndexData.Length / 2));
            w.Align(16, AlignFill.DescendingCounter);
            w.WriteRaw(lod.IndexData);
        }
    }

    /// <summary>Emit the SULC sub-chunk, whose payload is also addressed from its end.</summary>
    private void WriteClusters(ByteWriter w)
    {
        int start = w.Length;
        foreach (char c in TagClusters)
        {
            w.WriteU8((byte)c);
        }
        w.WriteU32(ClusterWord0);
        w.WriteU32(0);
        w.WriteU32(0);
        w.WriteU32(0);

        int payload = w.Length;
        foreach (XbgPart part in Parts)
        {
            w.WriteU32((uint)part.Clusters.Count);
            foreach (XbgCluster cluster in part.Clusters)
            {
                w.WriteU16Array([
                    cluster.MaterialIndex, cluster.FaceCount, cluster.FaceCount,
                    (ushort)(cluster.FaceCount * 3), cluster.Stride, cluster.VertexCount,
                    cluster.Flags,
                ]);
                w.WriteI16Array(cluster.Palette);
            }
        }

        w.PatchU32(start + 8, (uint)(w.Length - start));
        w.PatchU32(start + 12, (uint)(w.Length - payload));
    }
}
