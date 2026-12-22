using JackAll.Core;
using JackAll.App.FileHandlers.Mft;
using JackAll.Core.Mods;
using JackAll.Tools.World;
using Microsoft.Win32;
using System.Diagnostics;
using System.IO;
using System.Windows.Controls;
using System.Windows;
using System.Windows.Input;

namespace JackAll.App;

/// <summary>The Mods tab's handlers: adding/removing/reordering mods, legacy import, and building
/// or reverting the game's patch archives.</summary>
public partial class MainWindow
{
    /// <summary>Opens the selected mod's folder - the folder itself for a mod folder or the workspace,
    /// or the folder holding the zip.</summary>
    private void OpenModLocation_Click(object sender, RoutedEventArgs e)
    {
        if (_vm.SelectedMod is not { } mod) return;

        string folder = mod.Folder?.RootPath ?? Path.GetDirectoryName(((ZipModLayer)mod.Layer).ZipPath)!;

        Directory.CreateDirectory(folder);
        Process.Start(new ProcessStartInfo(folder) { UseShellExecute = true });
    }

    private void AddMod_Click(object sender, RoutedEventArgs e)
    {
        var dialog = new OpenFileDialog
        {
            Title = "Add a mod",
            Filter = "Mod archives (*.zip)|*.zip",
            Multiselect = true,
        };
        if (dialog.ShowDialog(this) != true) return;

        foreach (string path in dialog.FileNames)
        {
            try
            {
                var layer = new ZipModLayer(path);

                if (layer.Hashes.Count == 0 && layer.FragmentOverrides.Count == 0
                    && layer.PluginPaths.Count == 0)
                {
                    Warn($"'{Path.GetFileName(path)}' has no files this game recognises.\n\n" +
                         "A mod zip contains a mods\\ folder with the game's own structure - for " +
                         "example mods\\worlds\\world1\\generated\\… - and/or an FCSE plugin under " +
                         "a plugins\\ folder.");
                    continue;
                }

                InsertAboveActive(layer);
            }
            catch (Exception ex)
            {
                Warn($"Couldn't read '{Path.GetFileName(path)}': {ex.Message}");
            }
        }

        _vm.Reindex();
        _vm.SaveConfig();
    }

    /// <summary>Adds a folder laid out like a mod zip - a mod's <c>layer</c> folder - as a mod that can be made active.</summary>
    private void AddModFolder_Click(object sender, RoutedEventArgs e)
    {
        var dialog = new OpenFolderDialog { Title = "Add a mod folder" };
        if (dialog.ShowDialog(this) != true) return;

        string path = AppConfig.FullPathOf(dialog.FolderName);
        if (_vm.Mods.Any(m => m.Folder?.RootPath.Equals(path, StringComparison.OrdinalIgnoreCase) == true))
        {
            Warn($"'{path}' is already in the list.");
            return;
        }

        FolderModLayer layer;
        try
        {
            layer = MainViewModel.OpenModFolder(path);
        }
        catch (InvalidDataException ex)
        {
            Warn($"Couldn't read '{path}': {ex.Message}");
            return;
        }

        // An empty folder is a new mod; files with no mods\ or plugins\ around them mean the wrong folder.
        bool laidOut = Directory.Exists(Path.Combine(path, "mods")) || Directory.Exists(Path.Combine(path, "plugins"));
        if (!laidOut && Directory.EnumerateFileSystemEntries(path).Any())
        {
            Warn($"'{path}' has no mods\\ or plugins\\ folder. Pick the folder that holds them - for a mod " +
                 "in a project, usually its layer\\ folder.");
            return;
        }

        InsertAboveActive(layer);
        _vm.Reindex();
        _vm.SaveConfig();
    }

    private void InsertAboveActive(IModLayer layer)
        => _vm.Mods.Insert(_vm.Mods.Count(m => !m.IsActive), new ModRow(layer));

    /// <summary>Makes a row active when its radio is checked; the binding checking the active row's own radio is ignored.</summary>
    private void MakeActive_Checked(object sender, RoutedEventArgs e)
    {
        if ((sender as FrameworkElement)?.DataContext is not ModRow { CanBeActive: true, IsActive: false } row) return;

        _vm.MakeActive(row);
        ModGrid.SelectedItem = row;
        _vm.Reindex();
        _vm.SaveConfig();
        _vm.Status = $"Your edits now go to {_vm.ActiveName}.";
    }

    /// <summary>
    /// "Import legacy…": picks a zip carrying a full replacement patch.dat/patch.fat (the old
    /// build_patch.bat-style workflow) and stages only what it actually changed relative to the base
    /// game straight into the active layer - see <see cref="MainViewModel.ImportLegacyMod"/>. Unlike
    /// <see cref="AddMod_Click"/>, this doesn't add a new row to the Mods grid: the result becomes your
    /// own workspace edits, ready to zip up and share once you're happy with it.
    /// </summary>
    private async void ImportLegacy_Click(object sender, RoutedEventArgs e)
    {
        var dialog = new OpenFileDialog
        {
            Title = "Import a legacy mod (a zip containing patch.dat and patch.fat)",
            Filter = "Mod archives (*.zip)|*.zip",
        };
        if (dialog.ShowDialog(this) != true) return;

        _vm.Busy = true;
        try
        {
            LegacyImportResult result = await _vm.ImportLegacyMod(dialog.FileName);

            string fragmentsNote = result.FragmentsImported > 0
                ? $" + {result.FragmentsImported:N0} container fragments"
                : string.Empty;
            _vm.Status =
                $"Imported '{Path.GetFileName(dialog.FileName)}': {result.Imported:N0} changed files{fragmentsNote} " +
                $"staged to {_vm.ActiveName}, {result.Skipped:N0} files and fragments identical to the base game left " +
                $"out. Select the {_vm.ActiveLayer?.Name} row to review them, then zip it up to share.";

            if (result.Refused.Count > 0)
            {
                Warn(
                    "This mod changed these in a way a fragment override can't express, and shipping the whole "
                    + "file would replace every other mod's copy of it, so they were left out:\n\n"
                    + string.Join('\n', result.Refused.Select(r => $"  {r.ContainerPath} — {r.Reason}")));
            }

            if (result.WholeFile.Count > 0)
            {
                const int shown = 10;
                Warn(
                    $"{result.WholeFile.Count:N0} file(s) were imported whole rather than one fragment at a time, "
                    + "so they replace other mods' whole copies of these files instead of merging with them:\n\n"
                    + string.Join('\n', result.WholeFile.Take(shown).Select(r => $"  {r.ContainerPath} — {r.Reason}"))
                    + (result.WholeFile.Count > shown ? $"\n  ... and {result.WholeFile.Count - shown:N0} more" : ""));
            }

            if (result.Unreachable.Count > 0)
            {
                const int shown = 10;
                Warn(
                    "Parts of this mod were left behind rather than staged:\n\n"
                    + string.Join('\n', result.Unreachable.Take(shown).Select(r => $"  {r.ContainerPath} — {r.Reason}"))
                    + (result.Unreachable.Count > shown ? $"\n  ... and {result.Unreachable.Count - shown:N0} more" : ""));
            }
        }
        catch (Exception ex)
        {
            Warn($"Couldn't import that mod: {ex.Message}");
        }
        finally
        {
            _vm.Busy = false;
        }
    }

    private void RescanMods_Click(object sender, RoutedEventArgs e)
    {
        _vm.RescanMods();
        if (_vm.ModsWarning is { } warning)
        {
            Warn(warning);
        }
    }

    private async void MakeFont_Click(object sender, RoutedEventArgs e)
    {
        var wizard = new FontWizardWindow { Owner = this };
        if (wizard.ShowDialog() != true || wizard.Built is not { } built)
        {
            return;
        }

        try
        {
            Mouse.OverrideCursor = Cursors.Wait;
            int staged = await _vm.StageFontAsync(built);
            _vm.Status = $"Staged {built.Font.Name}, {staged} file(s). A UI text draws in it once its FONTFAMILY names "
                + $"{built.Font.Name}; deploy mods to see it in game.";
        }
        catch (Exception ex)
        {
            Warn($"Couldn't stage that font: {ex.Message}");
        }
        finally
        {
            Mouse.OverrideCursor = null;
        }
    }

    /// <summary>Reports archetype edits a later entity library overrides - the silent failure the
    /// library's replace-by-name rule makes easy, since the edited file really did change.</summary>
    private async void LintArchetypes_Click(object sender, RoutedEventArgs e)
    {
        var button = (Button)sender;
        button.IsEnabled = false;
        try
        {
            IReadOnlyList<DeadEdit> dead = await _vm.LintArchetypes();
            if (dead.Count == 0)
            {
                _vm.Status = "No dead archetype edits - every edited archetype is the copy the game reads.";
                return;
            }

            const int shown = 10;
            IEnumerable<string> lines = dead
                .GroupBy(d => d.Source)
                .Select(byLayer =>
                    $"{byLayer.Key}:{Environment.NewLine}"
                    + string.Join(
                        Environment.NewLine,
                        byLayer.Take(shown).Select(d => $"  {d.Archetype} - overridden by {d.WinningPath}"))
                    + (byLayer.Count() > shown
                        ? $"{Environment.NewLine}  ... and {byLayer.Count() - shown:N0} more"
                        : ""));

            MessageBox.Show(
                this,
                $"{dead.Count:N0} archetype edit(s) change the file but nothing in game:"
                + $"{Environment.NewLine}{Environment.NewLine}{string.Join(Environment.NewLine, lines)}"
                + $"{Environment.NewLine}{Environment.NewLine}"
                + "Move the edit into the library that wins, or drop the archetype from the later one.",
                "JackAll", MessageBoxButton.OK, MessageBoxImage.Warning);
        }
        finally
        {
            button.IsEnabled = true;
        }
    }

    private void RemoveMod_Click(object sender, RoutedEventArgs e)
    {
        if (SelectedMod() is not { IsWorkspace: false, IsActive: false } row)
        {
            Warn("Pick a mod to remove. (The workspace holds your own edits and can't be removed - " +
                 "switch it off instead. The active mod folder can be removed once another layer is active.)");
            return;
        }

        _vm.Mods.Remove(row);
        _vm.Reindex();
        _vm.SaveConfig();
    }

    private void MoveUp_Click(object sender, RoutedEventArgs e) => MoveSelectedMod(-1);

    private void MoveDown_Click(object sender, RoutedEventArgs e) => MoveSelectedMod(+1);

    private void MoveSelectedMod(int delta)
    {
        if (SelectedMod() is not { IsActive: false } row) return;

        int from = _vm.Mods.IndexOf(row);
        int to = from + delta;

        // The active layer is always last; nothing may be moved past it.
        int lastMovable = _vm.Mods.Count(m => !m.IsActive) - 1;
        if (to < 0 || to > lastMovable) return;

        _vm.Mods.Move(from, to);
        ModGrid.SelectedItem = row;
        _vm.Reindex();
        _vm.SaveConfig();
    }

    private async void BuildAndApply_Click(object sender, RoutedEventArgs e)
    {
        if (_vm.Install is null) return;

        _vm.Busy = true;
        _vm.Status = "Building patch.dat…";
        try
        {
            if (await BuildWithShadersGuard() is not { } result)
            {
                return;
            }

            string pluginsNote = result.Plugins.Deployed + result.Plugins.Removed > 0
                ? $", {result.Plugins.Deployed:N0} plugin file(s) deployed, {result.Plugins.Removed:N0} removed"
                : string.Empty;
            string shadersSentence = result.ShadersObj.Describe();
            string shadersNote = shadersSentence.Length > 0 ? $", {shadersSentence}" : string.Empty;
            _vm.Status =
                $"Built patch.dat - {result.TotalEntries:N0} files "
                + $"({result.OverriddenEntries:N0} replaced, {result.AddedEntries:N0} added, "
                + $"{MainViewModel.FormatSize(result.OutputBytes)}{pluginsNote}{shadersNote}). Launch the game to see it.";

            _vm.SaveConfig();

            List<string> warnings = [.. result.Warnings()];
            if (warnings.Count > 0)
            {
                new DeployReportWindow("Deployed", $"Deployed, with {warnings.Count:N0} thing(s) to know:", warnings)
                    { Owner = this }.ShowDialog();
            }
        }
        catch (Exception ex)
        {
            _vm.Status = "Build failed - the game's files were not changed.";
            new DeployReportWindow("Build failed",
                "Your game is untouched: the new patch is written to a temporary file and only swapped in once it's complete.",
                [ex.Message]) { Owner = this }.ShowDialog();
        }
        finally
        {
            _vm.Busy = false;
        }
    }

    /// <summary>Builds the patch; when shadersobj.dat is not stock and has no backup, asks before
    /// building anyway. Null when the user declines.</summary>
    private async Task<BuildResult?> BuildWithShadersGuard()
    {
        try
        {
            return await _vm.BuildPatch();
        }
        catch (ShadersObjNotStockException)
        {
            if (MessageBox.Show(this,
                    "shadersobj.dat in your game folder isn't the original, and JackAll has no backup of it yet.\n\n" +
                    "Building now would keep it as the base game's shaders for good, including anything a mod " +
                    "already changed in it. Build anyway only if you know these are the original files.",
                    "Shaders are not original", MessageBoxButton.YesNo, MessageBoxImage.Warning) != MessageBoxResult.Yes)
            {
                _vm.Status = "Build cancelled - the game's files were not changed.";
                return null;
            }
            return await _vm.BuildPatch(force: true);
        }
    }

    private void RestoreVanilla_Click(object sender, RoutedEventArgs e)
    {
        if (_vm.Install is not { } install) return;

        if (!install.HasVanillaBackup)
        {
            Warn("There's no backup yet - nothing has been built, so the game is already unmodded.");
            return;
        }

        if (MessageBox.Show(this,
                "Remove every mod from the game and put its original files back?\n\n" +
                "Your mods and your workspace stay exactly where they are here in JackAll - this only un-applies them from the game.",
                "Remove all mods", MessageBoxButton.OKCancel, MessageBoxImage.Question) != MessageBoxResult.OK)
        {
            return;
        }

        install.RestoreVanilla();
        _vm.ReloadRewrittenArchives();

        IReadOnlyList<string> patchMismatches = VanillaHashesProvider.Value.Value
            .FindMismatches(install.DataDir, install.RewrittenArchiveRelativePaths());
        if (patchMismatches.Count > 0)
        {
            Warn("All mods were removed, but the restored patch.dat/patch.fat or shadersobj.dat/shadersobj.fat still don't match the " +
                 "known hash for a clean 1.03 Far Cry 2. This can happen if the backup JackAll made " +
                 "was already modded before this tool ever saw it, or if your game is a different " +
                 "version. Verifying the game files in Steam or GOG Galaxy is the safest way back to a truly clean install.");
        }

        _vm.Status = "All mods removed - the game's original files are back. Your mods are still listed here.";
    }

    private ModRow? SelectedMod() => ModGrid.SelectedItem as ModRow;

    private void ModGrid_SelectionChanged(object sender, SelectionChangedEventArgs e)
        => _vm.SelectedMod = ModGrid.SelectedItem as ModRow;
}
