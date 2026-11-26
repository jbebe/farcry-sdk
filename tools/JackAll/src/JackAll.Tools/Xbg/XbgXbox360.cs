using System.Buffers.Binary;

namespace JackAll.Tools.Xbg;

/// <summary>
/// One LOD of an Xbox 360 Far Cry 3 mesh as the PC stores it: vertices whose components are big-endian,
/// and each cluster a triangle strip, its vertices reordered along it, where the PC keeps triangle lists.
/// </summary>
internal static class XbgXbox360
{
    /// <summary>
    /// Swaps the LOD's vertices in place and unrolls its strips into lists, updating each submesh's index
    /// offset and each cluster's face count.
    /// </summary>
    public static void ToPc(XbgLod lod, IReadOnlyList<XbgPart> parts)
    {
        foreach (XbgVertexBuffer buffer in lod.VertexBuffers)
        {
            SwapVertices(lod.VertexData, buffer);
        }

        byte[] data = lod.IndexData;
        List<ushort> lists = new(data.Length / 2 * 3);
        XbgSubmeshRef[] submeshes = [.. lod.Submeshes.OrderBy(s => s.IndexOffset)];
        for (int n = 0; n < submeshes.Length; n++)
        {
            // A strip runs to the next one's start: its count word is one short, and a repeated index pads it.
            XbgSubmeshRef submesh = submeshes[n];
            int start = (int)submesh.IndexOffset;
            int end = n + 1 < submeshes.Length ? (int)submeshes[n + 1].IndexOffset : data.Length / 2;
            submesh.IndexOffset = (uint)lists.Count;
            parts[(int)submesh.Part].Clusters[(int)submesh.Cluster].FaceCount =
                (ushort)Unstrip(data.AsSpan(start * 2, (end - start) * 2), lists);
        }

        byte[] indices = new byte[lists.Count * 2];
        for (int i = 0; i < lists.Count; i++)
        {
            BinaryPrimitives.WriteUInt16LittleEndian(indices.AsSpan(i * 2), lists[i]);
        }
        lod.IndexData = indices;
    }

    // Each index after the first two closes a triangle, every other one wound the other way; a triangle
    // with a repeated vertex only joins two strips.
    private static int Unstrip(ReadOnlySpan<byte> strip, List<ushort> lists)
    {
        int triangles = 0;
        for (int i = 0; i + 2 < strip.Length / 2; i++)
        {
            ushort a = BinaryPrimitives.ReadUInt16BigEndian(strip[(i * 2)..]);
            ushort b = BinaryPrimitives.ReadUInt16BigEndian(strip[((i + 1) * 2)..]);
            ushort c = BinaryPrimitives.ReadUInt16BigEndian(strip[((i + 2) * 2)..]);
            if (a == b || b == c || a == c)
            {
                continue;
            }
            if ((i & 1) != 0)
            {
                (a, b) = (b, a);
            }
            lists.Add(a);
            lists.Add(b);
            lists.Add(c);
            triangles++;
        }
        return triangles;
    }

    // Positions and texture coordinates are 16-bit numbers or floats; the rest are four bytes taken as a word.
    private static void SwapVertices(byte[] data, XbgVertexBuffer buffer)
    {
        (List<(string Name, int Offset, int Size)> layout, int stride) = XbgFile.VertexLayout(buffer.Flags);
        if (stride != buffer.Stride)
        {
            throw new InvalidDataException($"Vertex flags 0x{buffer.Flags:X} make a {stride}-byte vertex; the buffer says {buffer.Stride}.");
        }
        (int Offset, int Size, int Width)[] components = [.. layout.Select(c => (c.Offset, c.Size,
            (c.Name is "pos" && c.Size == 8) || (c.Name.StartsWith("uv", StringComparison.Ordinal) && c.Size == 4) ? 2 : 4))];
        for (int vertex = 0; vertex < buffer.VertexCount; vertex++)
        {
            int at = (int)buffer.Offset + (vertex * stride);
            foreach ((int offset, int size, int width) in components)
            {
                for (int i = 0; i < size; i += width)
                {
                    data.AsSpan(at + offset + i, width).Reverse();
                }
            }
        }
    }
}
