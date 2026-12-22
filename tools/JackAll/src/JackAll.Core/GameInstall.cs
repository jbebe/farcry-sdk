using System.Xml.Linq;

namespace JackAll.Core;

/// <summary>A <c>.fat</c>/<c>.dat</c> pair JackAll rewrites on a build, and its <c>.vanilla</c> backup.</summary>
public sealed record ArchivePair(string Fat, string Dat)
{
    public string VanillaFat => Fat + GameInstall.VanillaSuffix;
    public string VanillaDat => Dat + GameInstall.VanillaSuffix;
    public bool HasBackup => File.Exists(VanillaFat) && File.Exists(VanillaDat);

    public IEnumerable<string> RelativePaths(string dataDir)
        => [Path.GetRelativePath(dataDir, Fat), Path.GetRelativePath(dataDir, Dat)];

    /// <summary>The backup file standing in for <paramref name="path"/> once a backup exists.</summary>
    public bool TryGetBase(string path, out string basePath)
    {
        basePath = path;
        if (!HasBackup)
        {
            return false;
        }
        if (string.Equals(path, Fat, StringComparison.OrdinalIgnoreCase))
        {
            basePath = VanillaFat;
        }
        else if (string.Equals(path, Dat, StringComparison.OrdinalIgnoreCase))
        {
            basePath = VanillaDat;
        }
        return basePath != path;
    }
}

/// <summary>What <see cref="GameInstall.RestoreVanilla"/> undid.</summary>
public readonly record struct RestoreResult(Mods.PluginSyncResult Plugins, bool ShadersObjRestored);

/// <summary>The live shadersobj pair is not stock and has no backup yet; <c>force</c> builds anyway.</summary>
public sealed class ShadersObjNotStockException(string message) : InvalidOperationException(message);

/// <summary>
/// A validated Far Cry 2 installation, and the custodian of the pristine patch backup.
/// </summary>
/// <remarks>
/// The build always regenerates patch.dat/.fat from the vanilla backup, never from whatever is
/// currently on disk. That single rule is what makes builds idempotent and "remove the mod, rebuild"
/// a true revert — without it, each build would layer on top of the last and there would be no way
/// back to a clean game short of reinstalling.
/// </remarks>
public sealed class GameInstall
{
    public const string VanillaSuffix = ".vanilla";

    public string RootPath { get; }
    public string BinDir => Path.Combine(RootPath, "bin");
    public string DataDir => Path.Combine(RootPath, "Data_Win32");
    public ArchivePair Patch { get; }
    public ArchivePair ShadersObj { get; }

    /// <summary>The archives a build rewrites from a <c>.vanilla</c> backup.</summary>
    public IReadOnlyList<ArchivePair> Rewritten => [Patch, ShadersObj];

    public string PatchFat => Patch.Fat;
    public string PatchDat => Patch.Dat;
    public string VanillaPatchFat => Patch.VanillaFat;
    public string VanillaPatchDat => Patch.VanillaDat;

    /// <summary>
    /// Sniffed archive-entry file types plus decoded `.fcb` fragment structure (see
    /// <see cref="Vfs.GameCache"/>) - a pure optimization over this specific install's own archive
    /// bytes, so it belongs beside them rather than tied to any particular tool's own folder. At the
    /// game root rather than under <see cref="DataDir"/>, matching every other JackAll-owned file
    /// here (see the Vortex extension's own <c>vortex-staging\</c>): JackAll finds the game's archives
    /// by globbing Data_Win32 for <c>*.fat</c>, so nothing of ours belongs inside it that isn't one.
    /// </summary>
    public string CacheFile => Path.Combine(RootPath, ".jackallcache");

    public bool HasVanillaBackup => Patch.HasBackup;

    /// <summary>The file the base game holds at <paramref name="path"/>: the vanilla backup in place of
    /// the live patch or shadersobj pair once there is one.</summary>
    public string BasePath(string path)
    {
        foreach (ArchivePair pair in Rewritten)
        {
            if (pair.TryGetBase(path, out string basePath))
            {
                return basePath;
            }
        }
        return path;
    }

    /// <summary>
    /// True when creating the vanilla backup right now would freeze a modded patch in as this
    /// install's base game: no backup exists yet and the live patch already looks modded. Headless
    /// callers refuse to build in this state unless forced — see <see cref="EnsureVanillaBackup"/>'s
    /// remarks for why that mistake is permanent.
    /// </summary>
    public bool BackupWouldCaptureMods => !HasVanillaBackup && LooksModded();

    /// <summary>The live patch.fat's entry count, or -1 when its index is unreadable.</summary>
    public int TryCountPatchEntries()
    {
        try
        {
            return Format.FatArchive.Read(PatchFat).Entries.Count;
        }
        catch
        {
            return -1;
        }
    }

    /// <summary>
    /// Every entry hash the *base game* has, read straight off the <c>.fat</c> indices — far cheaper
    /// than mounting a <see cref="Vfs.GameVfs"/> when all a caller needs is "does this hash exist".
    /// </summary>
    /// <remarks>
    /// A backup is read in place of its live archive once it exists: after even one deploy the live
    /// pair is JackAll's own build output, and counting a previous mod's added entries as "files the
    /// game has" would let <see cref="Mods.ModLayerInspector"/> score a wrong root as plausible.
    /// </remarks>
    public HashSet<uint> ReadBaseGameHashes(IProgress<string>? progress = null)
    {
        var hashes = new HashSet<uint>();
        foreach (string fat in EnumerateArchiveFats())
        {
            AddFatEntries(hashes, BasePath(fat), progress);
        }
        return hashes;
    }

    /// <summary>The stock shadersobj.fat's entry hashes, from the backup once there is one; empty when
    /// the install has no shadersobj archive. Read once: the stock set never changes.</summary>
    public IReadOnlySet<uint> StockShadersObjHashes => _stockShadersObjHashes.Value;

    private readonly Lazy<IReadOnlySet<uint>> _stockShadersObjHashes;

    private IReadOnlySet<uint> ReadShadersObjHashes()
    {
        var hashes = new HashSet<uint>();
        if (File.Exists(ShadersObj.Fat))
        {
            AddFatEntries(hashes, BasePath(ShadersObj.Fat), null);
        }
        return hashes;
    }

    private static void AddFatEntries(HashSet<uint> hashes, string fatPath, IProgress<string>? progress)
    {
        try
        {
            foreach (Format.FatEntry entry in Format.FatArchive.Read(fatPath).Entries)
            {
                hashes.Add(entry.Hash);
            }
        }
        catch (Exception ex) when (ex is InvalidDataException or EndOfStreamException or IOException)
        {
            // One unreadable index makes the answer incomplete, not wrong - the remaining archives
            // still tell us what they hold, and this is only ever used for scoring.
            progress?.Report($"Skipped unreadable index {fatPath}: {ex.Message}");
        }
    }

    private GameInstall(string rootPath)
    {
        RootPath = rootPath;
        Patch = new ArchivePair(Path.Combine(DataDir, "patch.fat"), Path.Combine(DataDir, "patch.dat"));
        ShadersObj = new ArchivePair(Path.Combine(DataDir, "shadersobj.fat"), Path.Combine(DataDir, "shadersobj.dat"));
        _stockShadersObjHashes = new Lazy<IReadOnlySet<uint>>(ReadShadersObjHashes);
    }

    /// <summary>Validates a candidate folder. Returns null with a reason when it isn't an FC2 install.</summary>
    public static GameInstall? TryOpen(string rootPath, out string error)
    {
        error = string.Empty;

        if (string.IsNullOrWhiteSpace(rootPath) || !Directory.Exists(rootPath))
        {
            error = "That folder doesn't exist.";
            return null;
        }

        var install = new GameInstall(rootPath);

        if (!File.Exists(Path.Combine(install.BinDir, "FarCry2.exe")))
        {
            error = "No bin\\FarCry2.exe here - this doesn't look like a Far Cry 2 folder.";
            return null;
        }
        if (!File.Exists(install.PatchFat) || !File.Exists(install.PatchDat))
        {
            error = "Data_Win32\\patch.fat / patch.dat are missing. Is the game fully installed and patched to 1.03?";
            return null;
        }

        return install;
    }

    /// <summary>Every .fat the engine can mount: those in Data_Win32 itself, its worlds folder and each
    /// DLC folder. The `.vanilla` backup pair is excluded: it's JackAll's own file, not a mountable
    /// archive (and Windows' 3-character-extension glob quirk would otherwise let "*.fat" match it).</summary>
    public IEnumerable<string> EnumerateArchiveFats()
        => Directory.EnumerateFiles(DataDir, "*.fat", SearchOption.AllDirectories)
            .Where(fat => !fat.EndsWith(VanillaSuffix, StringComparison.OrdinalIgnoreCase) && IsInArchiveFolder(fat));

    private bool IsInArchiveFolder(string fat)
    {
        string folder = Path.GetDirectoryName(Path.GetRelativePath(DataDir, fat)) ?? "";
        string top = folder.Split(Path.DirectorySeparatorChar)[0];
        return top.Length == 0
            || top.Equals("worlds", StringComparison.OrdinalIgnoreCase)
            || top.Equals(DlcFolder, StringComparison.OrdinalIgnoreCase);
    }

    private const string DlcFolder = "downloadcontent";

    /// <summary>The DLC archives a campaign mounts: each DLC's <c>toc.rml</c> lists them under the
    /// <c>FCXSingle</c> game mode. The engine searches them after patch.dat and before the base game.</summary>
    public IReadOnlySet<string> CampaignDlcArchiveFats()
    {
        var fats = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        string root = Path.Combine(DataDir, DlcFolder);
        if (!Directory.Exists(root))
        {
            return fats;
        }

        foreach (string dlc in Directory.EnumerateDirectories(root))
        {
            string toc = Path.Combine(dlc, "toc.rml");
            if (!File.Exists(toc) || !Format.Rml.RmlDocument.TryDeserialize(File.ReadAllBytes(toc), out var xml))
            {
                continue;
            }

            fats.UnionWith(xml.Descendants("Desc")
                .Where(desc => (string?)desc.Attribute("name") == "FCXSingle")
                .Elements("BigFile")
                .Select(bigFile => (string?)bigFile.Attribute("path"))
                .Where(name => !string.IsNullOrEmpty(name))
                .Select(name => Path.GetFullPath(Path.Combine(dlc, name + ".fat"))));
        }
        return fats;
    }

    /// <summary>
    /// Every .dat/.fat archive under Data_Win32 except patch and, once backed up, shadersobj, relative to
    /// <see cref="DataDir"/> — the base game's own files, which a legitimate install never modifies
    /// after the 1.03 patch. Checked against <see cref="VanillaHashes"/> once, at load, unlike
    /// the rewritten archives (see <see cref="RewrittenArchiveRelativePaths"/>), which the tool itself rewrites
    /// on every build and so is never a fair comparison here.
    /// </summary>
    public IEnumerable<string> EnumerateBaseArchiveRelativePaths()
    {
        foreach (string fat in EnumerateArchiveFats())
        {
            if (Rewritten.Any(pair => (pair == Patch || pair.HasBackup)
                && string.Equals(fat, pair.Fat, StringComparison.OrdinalIgnoreCase)))
            {
                continue;
            }

            yield return Path.GetRelativePath(DataDir, fat);

            string dat = Path.ChangeExtension(fat, ".dat");
            if (File.Exists(dat))
            {
                yield return Path.GetRelativePath(DataDir, dat);
            }
        }
    }

    /// <summary>The patch and shadersobj pairs' paths, relative to <see cref="DataDir"/> — for
    /// validating just-restored archives against <see cref="VanillaHashes"/> (see
    /// <c>MainWindow.RestoreVanilla_Click</c>).</summary>
    public IEnumerable<string> RewrittenArchiveRelativePaths()
        => Rewritten.SelectMany(pair => pair.RelativePaths(DataDir));

    /// <summary>
    /// Creates the pristine backup if it doesn't exist yet.
    /// </summary>
    /// <remarks>
    /// The danger this guards against: a user who already has a modded patch.dat (from the old
    /// build_patch.bat workflow, or a downloaded mod) would otherwise have that mod frozen in as
    /// their "vanilla", permanently baked into every future build with no way to remove it. So we
    /// only ever create the backup from a patch we have reason to believe is untouched.
    /// </remarks>
    public void EnsureVanillaBackup(Func<bool>? confirmSuspiciousPatch = null)
    {
        if (HasVanillaBackup)
        {
            return;
        }

        if (LooksModded() && confirmSuspiciousPatch?.Invoke() == false)
        {
            throw new InvalidOperationException(
                "The current patch.dat looks like it already contains mods. Restore the original " +
                "patch.dat/patch.fat (verify the game files in Steam) before using this tool, or " +
                "it will treat someone else's mod as the base game.");
        }

        CopyToBackup(Patch);
    }

    /// <summary>
    /// A heuristic, not a proof: the stock 1.03 patch archive is ~3.5 KB of index and a few MB of
    /// data. A patch carrying a mod is normally much larger, and usually has far more entries.
    /// </summary>
    public bool LooksModded()
    {
        try
        {
            var index = Format.FatArchive.Read(PatchFat);
            const int stockEntryCount = 216;
            return index.Entries.Count > stockEntryCount + 8;
        }
        catch
        {
            return false;
        }
    }

    /// <summary>
    /// Copies the stock shadersobj pair beside the live one, once. Refuses a live pair that is not stock
    /// unless <paramref name="force"/>; a null <paramref name="vanillaHashes"/> skips the check.
    /// </summary>
    public void EnsureShadersVanillaBackup(VanillaHashes? vanillaHashes, bool force)
    {
        if (ShadersObj.HasBackup)
        {
            return;
        }

        string[] files = [Path.GetFileName(ShadersObj.Dat), Path.GetFileName(ShadersObj.Fat)];
        IReadOnlyList<string> mismatches = vanillaHashes?.FindMismatches(DataDir, files) ?? [];
        if (mismatches.Count > 0 && !force)
        {
            throw new ShadersObjNotStockException(
                $"{string.Join(" and ", mismatches)} in Data_Win32 is not the stock file and there is no " +
                "shadersobj.dat.vanilla backup yet - building now would bake it in as the base game's " +
                "shaders. Restore the original files (verify the game files in your launcher) and try " +
                "again, or pass --force if the current files really are stock.");
        }

        CopyToBackup(ShadersObj);
    }

    private static void CopyToBackup(ArchivePair pair)
    {
        File.Copy(pair.Fat, pair.VanillaFat, overwrite: false);
        File.Copy(pair.Dat, pair.VanillaDat, overwrite: false);
    }

    /// <summary>Whether the live shadersobj pair differs from its backup, by length and then content.</summary>
    public bool ShadersObjIsModified()
        => ShadersObj.HasBackup
           && (Differs(ShadersObj.Dat, ShadersObj.VanillaDat) || Differs(ShadersObj.Fat, ShadersObj.VanillaFat));

    private static bool Differs(string live, string backup)
    {
        if (!File.Exists(live))
        {
            return true;
        }

        using FileStream a = File.OpenRead(live);
        using FileStream b = File.OpenRead(backup);
        if (a.Length != b.Length)
        {
            return true;
        }

        byte[] bufferA = new byte[1 << 20];
        byte[] bufferB = new byte[1 << 20];
        int read;
        while ((read = a.Read(bufferA)) > 0)
        {
            b.ReadExactly(bufferB, 0, read);
            if (!bufferA.AsSpan(0, read).SequenceEqual(bufferB.AsSpan(0, read)))
            {
                return true;
            }
        }
        return false;
    }

    /// <summary>Copies the stock shadersobj pair back when a backup exists and the live pair differs;
    /// true when it did.</summary>
    public bool RestoreShadersObj()
    {
        if (!ShadersObjIsModified())
        {
            return false;
        }
        CopyBackupOver(ShadersObj);
        return true;
    }

    private static void CopyBackupOver(ArchivePair pair)
    {
        Mods.ArchiveRewriter.CopyOver(pair.VanillaDat, pair.Dat);
        Mods.ArchiveRewriter.CopyOver(pair.VanillaFat, pair.Fat);
    }

    /// <summary>Restores the vanilla patch and shadersobj pairs and removes every JackAll-deployed
    /// plugin file.</summary>
    public RestoreResult RestoreVanilla()
    {
        if (!HasVanillaBackup)
        {
            throw new InvalidOperationException("There is no vanilla backup to restore from.");
        }
        CopyBackupOver(Patch);
        bool shadersObjRestored = RestoreShadersObj();
        return new RestoreResult(Mods.PluginSync.RemoveAll(this), shadersObjRestored);
    }
}
