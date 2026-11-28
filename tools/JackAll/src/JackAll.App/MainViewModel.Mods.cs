using JackAll.Core.Mods;
using JackAll.Core.Vfs;
using System.Collections.ObjectModel;
using System.ComponentModel;
using System.IO;

namespace JackAll.App;

/// <summary>The Mods-tab half of <see cref="MainViewModel"/>: the layer stack, its selection state,
/// and the merged-view reindex that follows every change to it.</summary>
public sealed partial class MainViewModel
{
    public ObservableCollection<ModRow> Mods { get; } = [];

    // Toggling a mod's checkbox should stick across restarts immediately, same as every other
    // Mods-tab action (add/remove/reorder) - rather than only on window close, where an unclean
    // exit would silently drop it.
    private void ModRow_PropertyChanged(object? sender, PropertyChangedEventArgs e)
    {
        if (e.PropertyName == nameof(ModRow.Enabled))
        {
            SaveConfig();
        }

        // The active row's file set changes live as the user stages/unstages files on the Files
        // tab (see ModRow.NotifyFileCountChanged) - if it's the one showing in the details panel right
        // now, that panel would otherwise go stale until the user clicks away and back.
        if (e.PropertyName == nameof(ModRow.FileCount) && sender is ModRow row && ReferenceEquals(row, SelectedMod))
        {
            SelectedModFiles = BuildModFileTree(row.Layer);
        }
    }

    /// <summary>True once there are at least two rows besides the active one, i.e. reordering is possible.</summary>
    public bool HasMultipleMods => Mods.Count(m => !m.IsActive) > 1;

    private ModRow? _selectedMod;
    public ModRow? SelectedMod
    {
        get => _selectedMod;
        set
        {
            if (_selectedMod == value) return;
            _selectedMod = value;
            OnPropertyChanged();
            OnPropertyChanged(nameof(HasSelectedMod));
            OnPropertyChanged(nameof(NoSelectedMod));
            SelectedModFiles = value is null ? [] : BuildModFileTree(value.Layer);
        }
    }

    public bool HasSelectedMod => SelectedMod is not null;
    public bool NoSelectedMod => SelectedMod is null;

    private ObservableCollection<ModFileNode> _selectedModFiles = [];
    public ObservableCollection<ModFileNode> SelectedModFiles
    {
        get => _selectedModFiles;
        private set { _selectedModFiles = value; OnPropertyChanged(); }
    }

    /// <summary>
    /// Every file this layer overrides, as a folder tree — plain overrides at their real (or
    /// <c>_hash\</c>-addressed, see <see cref="IModLayer"/>) path, and each splitting-.fcb fragment
    /// override nested under its container, however deep its id runs. Rebuilt fresh on every call:
    /// cheap, since a single mod's file count is orders of magnitude smaller than the whole VFS tree
    /// <see cref="BuildTree"/> maintains incrementally.
    /// </summary>
    private ObservableCollection<ModFileNode> BuildModFileTree(IModLayer layer)
    {
        var root = new ModFileNode("", isFile: false);

        foreach (uint hash in layer.Hashes)
        {
            InsertModFilePath(root, layer.PathOf(hash) ?? $"_hash\\{hash:x8}");
        }

        foreach ((uint containerHash, IReadOnlyList<FragmentOverride> fragments) in layer.FragmentOverrides)
        {
            // layer.PathOf(containerHash) is always null here, never a "this name isn't known"
            // signal: IModLayer.PathOf resolves a *whole-file* override by its own hash (see
            // FolderModLayer's _absolutePaths, keyed by each staged entry's own hash), and a
            // fragment-only override never adds its container's hash there - only the fragment's
            // own hash goes in. The container's real name still has to come from the game's own
            // name database, same as everywhere else that resolves a container's path.
            string containerPath = (_names is not null && _names.TryResolve(containerHash, out string? named))
                ? named
                : $"_hash\\{containerHash:x8}.fcb";
            foreach (FragmentOverride fragment in fragments)
            {
                InsertModFilePath(root, $"{containerPath}\\{fragment.FragmentId}");
            }
        }

        foreach (string pluginPath in layer.PluginPaths)
        {
            InsertModFilePath(root, $"plugins\\{pluginPath}");
        }

        SortModFileNodesRecursively(root);
        return root.Children;
    }

    private static void InsertModFilePath(ModFileNode root, string path)
    {
        ModFileNode current = root;
        string[] segments = path.Split('\\');
        for (int i = 0; i < segments.Length; i++)
        {
            bool isLeaf = i == segments.Length - 1;
            if (!current.ChildIndex.TryGetValue(segments[i], out ModFileNode? next))
            {
                next = new ModFileNode(segments[i], isLeaf);
                current.ChildIndex[segments[i]] = next;
                current.Children.Add(next);
            }
            current = next;
        }
    }

    /// <summary>Folders before files, alphabetical within each group - same convention as the Files
    /// tab's own tree (<see cref="SortRecursively"/>).</summary>
    private static void SortModFileNodesRecursively(ModFileNode node)
    {
        List<ModFileNode> sorted = [.. node.Children
            .OrderBy(c => c.IsFile)
            .ThenBy(c => c.Name, StringComparer.OrdinalIgnoreCase)];

        node.Children.Clear();
        foreach (ModFileNode child in sorted)
        {
            node.Children.Add(child);
            SortModFileNodesRecursively(child);
        }
    }

    private void LoadModsFromConfig()
    {
        Mods.Clear();
        List<string> unreadable = [];
        foreach (AppConfig.ModEntry entry in Config.Mods)
        {
            if (entry.Path == AppConfig.WorkspaceEntry)
            {
                if (Workspace is not null && Mods.All(m => !m.IsWorkspace))
                {
                    Workspace.Enabled = entry.Enabled;
                    Mods.Add(new ModRow(Workspace));
                }
                continue;
            }

            string path = AppConfig.FullPathOf(entry.Path);
            try
            {
                IModLayer? layer = Directory.Exists(path) ? OpenModFolder(path)
                    : File.Exists(path) ? new ZipModLayer(path)
                    : null;
                // A mod the user moved or deleted is dropped rather than crashing on start.
                if (layer is not null)
                {
                    layer.Enabled = entry.Enabled;
                    Mods.Add(new ModRow(layer));
                }
            }
            catch (InvalidDataException ex)
            {
                unreadable.Add($"{path}: {ex.Message}");
            }
        }

        // The workspace is always on the list: last when the config doesn't place it, as on a first start.
        if (Workspace is not null && Mods.All(m => !m.IsWorkspace))
        {
            Mods.Add(new ModRow(Workspace));
        }

        ModRow? activeRow = Mods.FirstOrDefault(m => m.CanBeActive && AppConfig.SameEntry(m.ConfigEntry, Config.Active))
            ?? Mods.FirstOrDefault(m => m.IsWorkspace);
        if (activeRow is not null)
        {
            MakeActive(activeRow);
        }

        List<string> warnings = [];
        if (unreadable.Count > 0)
        {
            warnings.Add($"JackAll can't read these mods and left them out:\n\n{string.Join("\n\n", unreadable)}");
        }
        if (activeRow?.IsWorkspace == true && Config.Active != AppConfig.WorkspaceEntry)
        {
            warnings.Add($"The active mod folder {Config.Active} isn't in the list, so your edits go to the workspace.");
        }
        ModsWarning = warnings.Count > 0 ? string.Join("\n\n", warnings) : null;
    }

    /// <summary>What the last read of the mod list left out, for the window to show; null when nothing.</summary>
    public string? ModsWarning { get; private set; }

    /// <summary>A mod folder as a layer, named after the mod: a folder called <c>layer</c> takes its parent's name.</summary>
    public static FolderModLayer OpenModFolder(string path)
    {
        string name = ModPipeline.DefaultLayerName(path);
        if (name.Equals("layer", StringComparison.OrdinalIgnoreCase) && Path.GetDirectoryName(path) is { } parent)
        {
            name = ModPipeline.DefaultLayerName(parent);
        }
        return new FolderModLayer(path, name);
    }

    /// <summary>Sends every edit to <paramref name="row"/>'s folder: it is switched on and moved last.</summary>
    public void MakeActive(ModRow row)
    {
        foreach (ModRow other in Mods.Where(m => m != row))
        {
            other.IsActive = false;
        }
        row.IsActive = true;
        row.Enabled = true;
        Mods.Move(Mods.IndexOf(row), Mods.Count - 1);
        OnPropertyChanged(nameof(HasMultipleMods));
    }

    /// <summary>The layer stack, in apply order — the active layer last, always.</summary>
    public IReadOnlyList<IModLayer> Layers => [.. Mods.Select(m => m.Layer)];

    /// <summary>
    /// Recomputes the merged view and rebuilds the tree. Fire-and-forget: the actual rebuild runs on
    /// a background thread, so a mod toggle never blocks the UI thread — even if it lands while the
    /// background `.fcb` indexing pass from <see cref="InitializeAsync"/> is still running. GameVfs's
    /// Rebuild and LoadFragments share one internal lock, so the two calls simply serialize there
    /// instead of racing; whichever finishes last is what the tree ends up showing.
    /// </summary>
    /// <param name="select">A path to select once the view is rebuilt, in whichever folder holds it;
    /// the file selected before otherwise.</param>
    public void Reindex(string? select = null) => _ = ReindexAsync(includeFragments: true, select);

    /// <summary>Raised once a reindex has applied the current layer stack: a save, a revert, a mod
    /// toggled or rescanned.</summary>
    public event Action? Reindexed;

    /// <summary>
    /// Re-reads every configured mod's zip from disk (see <see cref="LoadModsFromConfig"/>) and
    /// re-scans the active layer (via <see cref="Reindex"/>'s own <c>ActiveLayer.Rescan</c> call) -
    /// picks up a mod zip replaced/edited outside the app while it was running, without needing a
    /// restart. Drops any mod whose file has since vanished, same as startup does.
    /// </summary>
    public void RescanMods()
    {
        LoadModsFromConfig();
        Reindex();
        Status = "Mods rescanned from disk.";
    }

    /// <summary>
    /// <paramref name="includeFragments"/> is only ever false for <see cref="InitializeAsync"/>'s
    /// phase-1 call — it still needs the *real* layers applied (a workspace/mod edit staged in a
    /// previous session must show as modded the moment the window opens, not only after the first
    /// edit this session), just without paying for the full `.fcb` fragment decode before first
    /// paint. Every other caller goes through <see cref="Reindex"/>, which always wants the complete
    /// view.
    /// </summary>
    private async Task ReindexAsync(bool includeFragments, string? select = null)
    {
        if (_vfs is null) return;

        ActiveLayer?.Rescan();
        _reselectPath = select ?? SelectedFile?.Path;
        GameVfs vfs = _vfs;
        IReadOnlyList<IModLayer> layers = Layers;
        try
        {
            await Task.Run(() => vfs.Rebuild(layers, includeFragments));
        }
        catch (Exception ex)
        {
            Status = $"Couldn't rebuild the file list: {ex.Message}";
            return;
        }
        ForgetWorldIndexes();
        _shaders = null;

        // BuildTree() always ends by assigning SelectedFolder, and that setter already calls
        // RefreshFileList() on every set (even a no-op one) - a second call here would just cancel
        // that one via _refreshCts, wasting the scan and guaranteeing a caught-but-thrown
        // OperationCanceledException on every reindex.
        BuildTree();
        if (select is not null && FindByPath(select) is { } selected)
        {
            NavigateTo(selected);
        }

        // Every ModRow's FileCount/FileCountText is a computed property over its (never-replaced)
        // Layer, so nothing re-reads them without this - see ModRow.NotifyFileCountChanged.
        foreach (ModRow row in Mods)
        {
            row.NotifyFileCountChanged();
        }
        Reindexed?.Invoke();

        // The layer stack just changed, so the xref overlay describing it is stale. Only the overlay
        // is rebuilt - the base-archive index underneath it is unaffected by any mod toggle.
        await RefreshXrefOverlayAsync();
    }
}
