using System.Buffers.Binary;
using JackAll.Tools.Xbg;

namespace JackAll.Tests;

/// <summary>A Far Cry 3 mesh becomes a Far Cry 2 one that Far Cry 2's own reader takes whole.</summary>
public sealed class Fc3XbgTests
{
    // The hyena's donor: 42 nodes, 40 skinned, four LODs of 0x0BDA vertices, three materials.
    private const string Dog = "Xbg/Fc3/rdog_01.xbg";

    // A fish whose footer sits two bytes past its last chunk, on a 4-byte boundary.
    private const string Fish = "Xbg/Fc3/river_fish01.xbg";

    // The dog as the Xbox 360 prototype stores it: big-endian, each cluster a triangle strip.
    private const string XboxDog = "Xbg/Fc3/Xbox360/rdog_01.xbg";

    [Fact]
    [Trait("Category", "RequiresFixture")]
    public void Fixtures_are_present() => Fixture.AssertPresent(Dog, Fish, XboxDog);

    /// <summary>The strips come out as lists of the PC file's triangles, wound the same, in another order.</summary>
    [Fact]
    public void An_Xbox_360_mesh_converts_to_the_PC_ones_triangles()
    {
        if (Fixture.Read(XboxDog) is not { } xbox || Fixture.Read(Dog) is not { } pc)
        {
            return;
        }

        XbgFile fromXbox = XbgFile.Parse(XbgFile.FromFc3(xbox).Write());
        XbgFile fromPc = XbgFile.Parse(XbgFile.FromFc3(pc).Write());

        Assert.Equal(Clusters(fromPc), Clusters(fromXbox));
        Assert.Equal(fromPc.Lods.Count, fromXbox.Lods.Count);
        Assert.All(fromPc.Lods.Zip(fromXbox.Lods), lods => Assert.Equal(Triangles(lods.First), Triangles(lods.Second)));
    }

    [Theory]
    [InlineData(Dog, 42, 4)]
    [InlineData(Fish, 8, 2)]
    public void Converts_to_a_mesh_Far_Cry_2_reads_back_unchanged(string fixture, int nodes, int lods)
    {
        if (Fixture.Read(fixture) is not { } bytes)
        {
            return;
        }

        byte[] written = XbgFile.FromFc3(bytes).Write();
        XbgFile mesh = XbgFile.Parse(written);

        Assert.Equal(XbgFile.VersionFc2, mesh.Version);
        Assert.DoesNotContain(mesh.Chunks, chunk => chunk.Tag == XbgFile.TagSkeletonFlag);
        Assert.Equal(nodes, mesh.Nodes.Count);
        Assert.Equal(lods, mesh.Lods.Count);
        Assert.Equal(mesh.Parts.Count, mesh.PartRefs.Count);
        Fixture.AssertSameBytes(fixture, written, mesh.Write());
    }

    /// <summary>
    /// A misread cluster shifts every palette after it, which then names nodes that are not skinning
    /// bones. Far Cry 3 pads a palette with -1 or with its first bone.
    /// </summary>
    [Fact]
    public void Every_palette_slot_names_a_skinning_node()
    {
        if (Fixture.Read(Dog) is not { } bytes)
        {
            return;
        }

        XbgFile mesh = XbgFile.FromFc3(bytes);
        List<XbgCluster> clusters = [.. mesh.Parts.SelectMany(part => part.Clusters)];
        Assert.All(clusters, cluster => Assert.NotEqual(XbgFile.EmptySlot, cluster.Palette[0]));
        IEnumerable<short> slots = clusters.SelectMany(cluster => cluster.Palette).Where(slot => slot != XbgFile.EmptySlot);
        Assert.All(slots, slot => Assert.True(mesh.Nodes[slot].SkinIndex >= 0, $"slot {slot}"));
        Assert.Equal(mesh.BindMatrices.Count, mesh.Nodes.Count(node => node.SkinIndex >= 0));
    }

    private static List<string> Clusters(XbgFile mesh)
        => [.. mesh.Parts.SelectMany(part => part.Clusters)
            .Select(c => $"{c.MaterialIndex} {c.FaceCount} {c.VertexCount} {string.Join(',', c.Palette)}")];

    // Each triangle as its vertices' bytes, starting from the least so the winding stays, sorted.
    private static List<string> Triangles(XbgLod lod)
    {
        XbgVertexBuffer buffer = Assert.Single(lod.VertexBuffers);
        string Vertex(int at)
        {
            int index = BinaryPrimitives.ReadUInt16LittleEndian(lod.IndexData.AsSpan(at * 2));
            return Convert.ToHexString(lod.VertexData, (int)(buffer.Offset + (index * buffer.Stride)), (int)buffer.Stride);
        }

        List<string> triangles = [];
        for (int at = 0; at < lod.IndexData.Length / 2; at += 3)
        {
            string[] corners = [Vertex(at), Vertex(at + 1), Vertex(at + 2)];
            int first = Array.IndexOf(corners, corners.Min(StringComparer.Ordinal));
            triangles.Add(string.Join(' ', corners.Skip(first).Concat(corners.Take(first))));
        }
        return [.. triangles.Order(StringComparer.Ordinal)];
    }
}
