using System.IO;
using IniParser;
using IniParser.Model;

namespace JackAll.App;

/// <summary>
/// config.ini, sitting next to the exe.
/// </summary>
/// <remarks>
/// INI rather than JSON because this file is meant to be hand-edited and pasted into forum posts by
/// people who don't program. A stray trailing comma kills a JSON file; an INI shrugs.
///
/// A disabled mod is marked by a '!' in front of its path rather than by commenting the line out.
/// Commenting-out reads better but means round-tripping comments through the parser to remember
/// which mods exist-but-are-off, and that machinery is worse than the problem it solves. '!' is one
/// character, obvious on sight, and survives hand-editing.
/// </remarks>
public sealed class AppConfig
{
    private const string GameSection = "game";
    private const string ModsSection = "mods";
    private const string UiSection = "ui";
    private const string DeploySection = "deploy";
    private const char DisabledMarker = '!';

    private static string ExeDir => AppContext.BaseDirectory;

    public static string ConfigPath => Path.Combine(ExeDir, "config.ini");

    public static string CrashLogPath => Path.Combine(ExeDir, "crash.log");

    /// <summary>Fixed by design — the staging area is not something a user should have to locate.</summary>
    public static string WorkspaceDir => Path.Combine(ExeDir, "workspace");

    /// <summary>
    /// Everything the tool ships or writes that isn't <see cref="ConfigPath"/> or
    /// <see cref="WorkspaceDir"/> — kept out of the exe's own folder so that folder stays just
    /// "JackAll.exe, config.ini, workspace\" to look at.
    /// </summary>
    private static string DataDir => Path.Combine(ExeDir, "data");

    /// <summary>
    /// The hash -> filename dictionary. A fixed part of the product, not something a user picks or
    /// edits.
    /// </summary>
    public static string NamesFile => Path.Combine(DataDir, ".itemhashes");

    /// <summary>The Map tab's saved prefabs, one bundle each. Outside the workspace, which would take
    /// every file in it for mod content.</summary>
    public static string PrefabsDir => Path.Combine(DataDir, "prefabs");

    /// <summary>
    /// Sniffed file types for the game's read-only archives, plus decoded `.fcb` fragment structure
    /// (see <c>FcbFragments</c>) — one file for both, since they share the same lifecycle:
    /// safe to delete at any time, rebuilt on the next launch. Deleting it is the supported way to
    /// recover if the game itself is reinstalled or patched underneath us.
    /// </summary>
    public static string CacheFile => Path.Combine(DataDir, ".appcache");

    /// <summary>
    /// The built hash reference graph (see <see cref="JackAll.Core.Xrefs.ReferenceIndex"/>) — same
    /// lifecycle and same recovery story as <see cref="CacheFile"/>: safe to delete at any time,
    /// rebuilt on the next launch, and deleting it is how you recover if the game is reinstalled or
    /// patched underneath us. Its own file rather than another section of the cache because it is an
    /// order of magnitude larger (tens of MB against tens of KB), which makes it the one piece
    /// someone might want to delete on its own to reclaim the space.
    /// </summary>
    public static string XrefFile => Path.Combine(DataDir, ".xrefs");

    /// <summary>
    /// Far Cry 2's .fcb class/member name-and-type config (wobatt's improved binary_classes.xml) — a
    /// fixed part of the product, same reasoning as <see cref="NamesFile"/>. Missing is not fatal: the
    /// .fcb handler falls back to hash-only/BinHex for everything (see <c>FcbClassDefinitions.Empty</c>).
    /// </summary>
    public static string BinaryClassesFile => Path.Combine(DataDir, ".fcbclasses");

    /// <summary>The engine's registered entity and component classes, merged over
    /// <see cref="BinaryClassesFile"/>. Missing is not fatal: the XML alone still loads.</summary>
    public static string ComponentSchemaFile => Path.Combine(DataDir, ".componentschema");

    /// <summary>
    /// Reference archive hashes for a clean 1.03 install (see
    /// <see cref="JackAll.Core.VanillaHashes"/>) — same shipped-asset treatment as
    /// <see cref="NamesFile"/>/<see cref="BinaryClassesFile"/>. Missing is not fatal: validation
    /// against an empty hash set simply finds nothing to flag.
    /// </summary>
    public static string VanillaHashesFile => Path.Combine(DataDir, ".archivehashes");

    /// <summary>
    /// The reachability verdicts for the retail game (see <c>jackall-cli xref reach</c>) - which
    /// base-game files no engine code path can open. A fixed part of the product, same treatment as
    /// <see cref="NamesFile"/>. Missing is not fatal: nothing is hidden and no edit is questioned.
    /// </summary>
    public static string ReachFile => Path.Combine(DataDir, ".reachlist");

    /// <summary>What each retail model, texture, sound bank and shader object is and where it belongs (the
    /// tables of <c>tools/asset-tags</c>). Missing is not fatal: files show no label and <c>tag:</c> finds
    /// nothing.</summary>
    public static string[] TagFiles =>
    [
        Path.Combine(DataDir, ".modeltags"),
        Path.Combine(DataDir, ".texturetags"),
        Path.Combine(DataDir, ".soundtags"),
        Path.Combine(DataDir, ".shadertags"),
    ];

    /// <summary>
    /// A savegame-specific hash -> name table (see <see cref="JackAll.App.FileHandlers.Sav.SaveGameCompiledFieldNames"/>)
    /// recovered by CRC32 dictionary-matching every string constant in the game's Linux dedicated-server
    /// binary against the exact hashes a real save's <c>PersistenceDB</c> tree uses - a fixed part of the
    /// product, same reasoning as <see cref="BinaryClassesFile"/>. Missing is not fatal: those hashes
    /// just stay unresolved in the Saves tab's tree view.
    /// </summary>
    public static string SaveGameFieldNamesFile => Path.Combine(DataDir, ".savegamefieldnames");

    public string GamePath { get; set; } = string.Empty;

    /// <summary>The entry in <see cref="Mods"/> that stands for <see cref="WorkspaceDir"/>.</summary>
    public const string WorkspaceEntry = "workspace";

    /// <summary>Zip paths, folder paths and <see cref="WorkspaceEntry"/>, in apply order — later ones win.</summary>
    public List<ModEntry> Mods { get; init; } = [new ModEntry(WorkspaceEntry, true)];

    /// <summary>Where edits go: <see cref="WorkspaceEntry"/> or a folder path in <see cref="Mods"/>.</summary>
    public string Active { get; set; } = WorkspaceEntry;

    public AppTheme Theme { get; set; } = AppTheme.System;

    /// <summary>Deploy stops at a value two mods set differently.</summary>
    public bool StopOnConflict { get; set; }

    public sealed record ModEntry(string Path, bool Enabled);

    public static AppConfig Load()
    {
        if (!File.Exists(ConfigPath))
        {
            return new AppConfig();
        }

        var parser = new FileIniDataParser();
        parser.Parser.Configuration.SkipInvalidLines = true;
        IniData data = parser.ReadFile(ConfigPath);

        var config = new AppConfig
        {
            GamePath = data[GameSection]["path"]?.Trim() ?? string.Empty,
            Mods = [],
        };

        if (Enum.TryParse(data[UiSection]["theme"]?.Trim(), ignoreCase: true, out AppTheme theme))
        {
            config.Theme = theme;
        }

        config.StopOnConflict = bool.TryParse(data[DeploySection]["stoponconflict"]?.Trim(), out bool stop) && stop;

        // Keys are ordinals ("1", "2", …) purely so the file reads as an ordered list; the numbers
        // themselves carry no meaning beyond sort order.
        foreach (KeyData key in data[ModsSection]
                     .Where(k => int.TryParse(k.KeyName, out int n) && n > 0)
                     .OrderBy(k => int.Parse(k.KeyName)))
        {
            if (ParseEntry(key.Value) is { } entry)
            {
                config.Mods.Add(entry);
            }
        }

        // "0" is the workspace's on/off state from before it took a place in the list, when it was always last.
        if (config.Mods.All(m => m.Path != WorkspaceEntry) && ParseEntry(data[ModsSection]["0"]) is { Path: WorkspaceEntry } legacy)
        {
            config.Mods.Add(legacy);
        }

        config.Active = data[ModsSection]["active"]?.Trim() is { Length: > 0 } active ? active : WorkspaceEntry;
        return config;
    }

    private static ModEntry? ParseEntry(string? value)
    {
        value = value?.Trim() ?? string.Empty;
        return value.Length == 0 ? null : new ModEntry(value.TrimStart(DisabledMarker).Trim(), value[0] != DisabledMarker);
    }

    /// <summary>An entry's path made absolute against the exe's folder.</summary>
    public static string FullPathOf(string path)
        => Path.GetFullPath(Path.IsPathRooted(path) ? path : Path.Combine(ExeDir, path))
            .TrimEnd(Path.DirectorySeparatorChar);

    /// <summary>Whether two entries name the same mod, paths compared absolute and without case.</summary>
    public static bool SameEntry(string a, string b)
        => a == WorkspaceEntry || b == WorkspaceEntry
            ? a == b
            : FullPathOf(a).Equals(FullPathOf(b), StringComparison.OrdinalIgnoreCase);

    public void Save()
    {
        var data = new IniData();

        data.Sections.AddSection(GameSection);
        data.Sections.GetSectionData(GameSection).Comments.AddRange(
        [
            " Far Cry 2 install folder - must contain bin\\FarCry2.exe and Data_Win32\\patch.fat",
        ]);
        data[GameSection]["path"] = GamePath;

        data.Sections.AddSection(ModsSection);
        data.Sections.GetSectionData(ModsSection).Comments.AddRange(
        [
            " Applied top to bottom - if two mods change the same file, the lower one wins.",
            $" Each entry is a mod's zip, a mod folder, or {WorkspaceEntry}: the folder of your own edits beside JackAll.",
            $" Put a {DisabledMarker} in front of an entry to turn it off without losing it.",
            $" active is where your edits go - {WorkspaceEntry} or a mod folder listed here - and it is applied last.",
        ]);

        int index = 1;
        foreach (ModEntry mod in Mods)
        {
            data[ModsSection][index++.ToString()] = mod.Enabled ? mod.Path : DisabledMarker + mod.Path;
        }
        data[ModsSection]["active"] = Active;

        data.Sections.AddSection(UiSection);
        data.Sections.GetSectionData(UiSection).Comments.Add(" theme is system, light or dark - system follows the Windows app mode");
        data[UiSection]["theme"] = Theme.ToString().ToLowerInvariant();

        data.Sections.AddSection(DeploySection);
        data.Sections.GetSectionData(DeploySection).Comments.Add(
            " stoponconflict true stops a deploy where two mods set one value differently; false lets the lower mod win");
        data[DeploySection]["stoponconflict"] = StopOnConflict ? "true" : "false";

        new FileIniDataParser().WriteFile(ConfigPath, data);
    }
}
