using JackAll.Core.Format;

namespace JackAll.Core.Mods;

/// <summary>What <see cref="ArchiveRewriter.Write"/> wrote.</summary>
internal readonly record struct RewriteResult(int Entries, int Overridden);

/// <summary>
/// Streams a source archive pair plus replacement entries into a fresh pair, written to temp files and
/// swapped in only once complete, so a failure leaves the destination as it was.
/// </summary>
internal static class ArchiveRewriter
{
    /// <summary>
    /// Raw-copies every source entry no replacement covers, in the source's own data order, then appends
    /// each replacement uncompressed. Source and destination may be the same pair only through a copy:
    /// pass the <c>.vanilla</c> pair as the source.
    /// </summary>
    public static RewriteResult Write(
        string sourceFat, string sourceDat, string destFat, string destDat, Dictionary<uint, byte[]> replacements)
    {
        var sourceIndex = FatArchive.Read(sourceFat);
        using var sourceData = File.OpenRead(sourceDat);

        byte[] stored = [];
        string tempDat = destDat + ".building";
        string tempFat = destFat + ".building";

        var entries = new List<FatEntry>(sourceIndex.Entries.Count + replacements.Count);
        int overridden = 0;

        try
        {
            using (var output = File.Create(tempDat))
            {
                // Offset order, not the index's hash order. The shipped .dat packs its entries
                // contiguously in an order of its own, so copying them in that same order makes a
                // no-mod build reproduce the original file byte for byte — which is what lets the
                // tests assert exact equality instead of merely "it still loads".
                foreach (var source in sourceIndex.Entries.OrderBy(e => e.Offset))
                {
                    // A replacement covers it; written below.
                    if (replacements.ContainsKey(source.Hash))
                    {
                        overridden++;
                        continue;
                    }

                    // Straight byte copy of the stored (still-compressed) payload.
                    if (stored.Length < source.StoredSize)
                    {
                        stored = new byte[source.StoredSize];
                    }
                    sourceData.Seek(source.Offset, SeekOrigin.Begin);
                    sourceData.ReadExactly(stored, 0, source.StoredSize);

                    long offset = output.Position;
                    output.Write(stored, 0, source.StoredSize);
                    entries.Add(source with { Offset = offset });
                }

                foreach ((uint hash, byte[] content) in replacements)
                {
                    long offset = output.Position;
                    output.Write(content);

                    // An uncompressed entry carries an uncompressed size of 0.
                    entries.Add(new FatEntry(
                        Hash: hash,
                        Offset: offset,
                        CompressedSize: content.Length,
                        UncompressedSize: 0,
                        Compression: CompressionScheme.None));
                }
            }

            FatArchive.FromEntries(entries, sourceIndex.Flags).Write(tempFat);

            // Only now, with both files fully written, replace the live pair.
            ReplaceFile(tempDat, destDat);
            ReplaceFile(tempFat, destFat);
        }
        catch
        {
            SafeDelete(tempDat);
            SafeDelete(tempFat);
            throw;
        }

        return new RewriteResult(entries.Count, overridden);
    }

    /// <summary>Copies a file over <paramref name="destPath"/> through a temp file and
    /// <see cref="ReplaceFile"/>, so a reader holding the destination open does not block it.</summary>
    public static void CopyOver(string sourcePath, string destPath)
    {
        string temp = destPath + ".building";
        try
        {
            File.Copy(sourcePath, temp, overwrite: true);
            ReplaceFile(temp, destPath);
        }
        catch
        {
            SafeDelete(temp);
            throw;
        }
    }

    /// <summary>
    /// Swaps <paramref name="tempPath"/> into <paramref name="destPath"/>'s place, renaming the live
    /// file aside first: a reader may hold it open (the App's <c>GameVfs</c>), and while one does, an
    /// overwriting move is refused and a delete keeps the name taken on Windows 10 1809 and older.
    /// </summary>
    private static void ReplaceFile(string tempPath, string destPath)
    {
        string aside = $"{destPath}.{Guid.NewGuid():N}.old";
        if (File.Exists(destPath))
        {
            File.Move(destPath, aside);
        }
        try
        {
            File.Move(tempPath, destPath);
        }
        catch
        {
            if (File.Exists(aside)) File.Move(aside, destPath);
            throw;
        }
        SafeDelete(aside);
    }

    private static void SafeDelete(string path)
    {
        try
        {
            if (File.Exists(path)) File.Delete(path);
        }
        catch
        {
            // Best effort: a leftover file is noise, not damage.
        }
    }
}
