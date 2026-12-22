using System.IO.Compression;
using JackAll.Core;
using JackAll.Core.Format;
using JackAll.Core.Format.Fcb;
using JackAll.Core.Format.Rml;
using JackAll.Core.Mods;
using JackAll.Core.Naming;
using JackAll.Core.Vfs;
using JackAll.Tools.World;

namespace JackAll.Tests;

/// <summary>
/// The builder writes to the user's game folder, so these tests run against a throwaway copy built
/// from the patch.dat/.fat fixture (extracted from a real install) rather than the game folder
/// itself. What's being pinned down here is the property the whole safety story rests on: the
/// output depends only on the vanilla backup and the enabled layers, never on what is currently
/// sitting in patch.dat.
/// </summary>
public class PatchBuilderTests : IDisposable
{
    private readonly string _sandbox;
    private readonly GameInstall? _install;

    public PatchBuilderTests()
    {
        _sandbox = Path.Combine(Path.GetTempPath(), "fc2mm-tests", Guid.NewGuid().ToString("N"));

        if (Fixture.Locate(FatArchiveTests.Fat) is not { } fixtureFat
            || Fixture.Locate(FatArchiveTests.Dat) is not { } fixtureDat) return;

        // A fake install: real patch.dat/.fat (the thing under test), stub exe, nothing else. This
        // keeps the copy at a few MB instead of the ~5 GB the whole game would cost.
        Directory.CreateDirectory(Path.Combine(_sandbox, "bin"));
        Directory.CreateDirectory(Path.Combine(_sandbox, "Data_Win32"));
        File.WriteAllText(Path.Combine(_sandbox, "bin", "FarCry2.exe"), "stub");
        File.Copy(fixtureFat, Path.Combine(_sandbox, "Data_Win32", "patch.fat"));
        File.Copy(fixtureDat, Path.Combine(_sandbox, "Data_Win32", "patch.dat"));

        _install = GameInstall.TryOpen(_sandbox, out _);
    }

    [Fact]
    public void Building_with_no_mods_reproduces_the_vanilla_patch_exactly()
    {
        if (_install is null) return;

        byte[] originalDat = File.ReadAllBytes(_install.PatchDat);
        byte[] originalFat = File.ReadAllBytes(_install.PatchFat);

        PatchBuilder.Build(_install, []);

        // Not merely "the game still runs": the bytes are identical. If this holds, the builder is
        // faithfully round-tripping every vanilla entry, including all 213 LZO-compressed ones.
        Assert.Equal(originalDat, File.ReadAllBytes(_install.PatchDat));
        Assert.Equal(originalFat, File.ReadAllBytes(_install.PatchFat));
    }

    [Fact]
    public void Building_repeatedly_is_idempotent()
    {
        if (_install is null) return;

        var mod = MakeZipMod("test_mod", ("mods/engine/gamemodes/gamemodesconfig.xml", "hello"u8.ToArray()));

        PatchBuilder.Build(_install, [mod]);
        byte[] first = File.ReadAllBytes(_install.PatchDat);

        PatchBuilder.Build(_install, [mod]);
        byte[] second = File.ReadAllBytes(_install.PatchDat);

        // The trap this guards: a builder that reads the live patch.dat would append the mod again
        // on every build, growing the archive without bound.
        Assert.Equal(first, second);
    }

    [Fact]
    public void Disabling_a_mod_and_rebuilding_restores_the_vanilla_bytes()
    {
        if (_install is null) return;

        byte[] vanilla = File.ReadAllBytes(_install.PatchDat);
        var mod = MakeZipMod("test_mod", ("mods/engine/gamemodes/gamemodesconfig.xml", "hello"u8.ToArray()));

        PatchBuilder.Build(_install, [mod]);
        Assert.NotEqual(vanilla, File.ReadAllBytes(_install.PatchDat));

        mod.Enabled = false;
        PatchBuilder.Build(_install, [mod]);

        // "Uninstalling" a mod has to actually uninstall it, with no reinstall required.
        Assert.Equal(vanilla, File.ReadAllBytes(_install.PatchDat));
    }

    [Fact]
    public void An_override_replaces_the_vanilla_entry_rather_than_duplicating_its_hash()
    {
        if (_install is null) return;

        const string path = "engine/gamemodes/gamemodesconfig.xml";
        uint hash = NameHash.Compute(path);
        byte[] content = "modded content"u8.ToArray();

        int vanillaCount = FatArchive.Read(_install.PatchFat).Entries.Count;
        var result = PatchBuilder.Build(_install, [MakeZipMod("m", ($"mods/{path}", content))]);

        var index = FatArchive.Read(_install.PatchFat);

        // One hash, one entry — a duplicate would make the engine's binary search pick arbitrarily.
        Assert.Single(index.Entries, e => e.Hash == hash);
        Assert.Equal(vanillaCount, index.Entries.Count);
        Assert.Equal(1, result.OverriddenEntries);
        Assert.Equal(0, result.AddedEntries);

        var entry = index.Entries.First(e => e.Hash == hash);
        Assert.Equal(CompressionScheme.None, entry.Compression);

        using var dat = File.OpenRead(_install.PatchDat);
        var actual = new byte[entry.StoredSize];
        dat.Seek(entry.Offset, SeekOrigin.Begin);
        dat.ReadExactly(actual);
        Assert.Equal(content, actual);
    }

    [Fact]
    public void A_file_with_an_unknown_name_can_still_be_overridden_via_the_hash_folder()
    {
        if (_install is null) return;

        // The whole point of the _hash convention: entries whose filename nobody has recovered are
        // still moddable, because you can address them by the only identity the engine cares about.
        const uint hash = 0x4A724578;
        byte[] content = "raw bytes"u8.ToArray();

        PatchBuilder.Build(_install, [MakeZipMod("m", ($"mods/_hash/{hash:x8}.xbt", content))]);

        var index = FatArchive.Read(_install.PatchFat);
        Assert.Contains(index.Entries, e => e.Hash == hash);
    }

    [Fact]
    public void Later_mods_win_over_earlier_ones()
    {
        if (_install is null) return;

        const string path = "engine/gamemodes/gamemodesconfig.xml";
        var first = MakeZipMod("first", ($"mods/{path}", "first"u8.ToArray()));
        var second = MakeZipMod("second", ($"mods/{path}", "second"u8.ToArray()));

        PatchBuilder.Build(_install, [first, second]);

        var index = FatArchive.Read(_install.PatchFat);
        var entry = index.Entries.First(e => e.Hash == NameHash.Compute(path));

        using var dat = File.OpenRead(_install.PatchDat);
        var actual = new byte[entry.StoredSize];
        dat.Seek(entry.Offset, SeekOrigin.Begin);
        dat.ReadExactly(actual);

        Assert.Equal("second"u8.ToArray(), actual);
    }

    [Fact]
    public void A_failed_build_leaves_the_existing_patch_untouched()
    {
        if (_install is null) return;

        byte[] before = File.ReadAllBytes(_install.PatchDat);

        var broken = new ThrowingModLayer();
        Assert.ThrowsAny<Exception>(() => PatchBuilder.Build(_install, [broken]));

        // A half-written patch.dat is a broken game install, so failure must be inert.
        Assert.Equal(before, File.ReadAllBytes(_install.PatchDat));
        Assert.False(File.Exists(_install.PatchDat + ".building"));
    }

    /// <summary>The App keeps patch.dat mounted while it deploys, so the build renames it aside.</summary>
    [Fact]
    public void A_build_moves_a_mounted_patch_aside_and_its_reader_keeps_the_old_bytes()
    {
        if (_install is null) return;

        var mod = MakeZipMod("test_mod", ("mods/engine/gamemodes/gamemodesconfig.xml", "hello"u8.ToArray()));
        using var mounted = DuniaArchive.Open(_install.PatchFat);
        FatEntry last = mounted.Entries.MaxBy(e => e.Offset)!;
        byte[] before = mounted.Read(last);

        PatchBuilder.Build(_install, [mod]);

        Assert.Equal(before, mounted.Read(last));
        Assert.Empty(Directory.GetFiles(_install.DataDir, "*.old"));
    }

    [Fact]
    public void A_fragment_override_is_assembled_into_its_container_rather_than_dropped()
    {
        if (_install is null) return;

        NameDatabase names = TestSupport.LoadNames();
        VfsFile container;
        string fragmentId;
        int vanillaFragmentCount;
        using (var vfs = GameVfs.Load(_install, names))
        {
            // A named container specifically: its own real path hashes back to its own hash, so
            // staging at "container's path + fragment id" (the normal, no-_hash\-needed case) works.
            VfsFile fragment = vfs.Files.Values.First(f => TestSupport.IsFcbFragment(f) && f.NameIsKnown);
            container = vfs.Files[fragment.ContainerHash!.Value];
            fragmentId = fragment.FragmentId!;

            FcbObject baseTree = FcbDocument.Deserialize(vfs.ReadOriginal((uint)container.Hash)!);
            vanillaFragmentCount = FcbFragments.List(baseTree).Count;
        }

        // A hand-built replacement, unrelated to the original content - before fragment overlays,
        // this path would have hashed as one opaque whole-file override under a synthetic hash that
        // means nothing to the engine, and the container's own hash would have copied through from
        // vanilla completely untouched. If that regressed, the rebuilt container just wouldn't
        // contain this value anywhere.
        var replacement = new FcbObject { TypeHash = 0xE0BDB3DB };
        replacement.Values.Add(0xDEADBEEF, [0x2A, 0x00, 0x00, 0x00]);
        string replacementXml = FcbXml.ToXml(replacement, FcbClassDefinitions.Empty);

        string fragmentPath = $"{container.Path}\\{fragmentId}";
        var mod = MakeZipMod("fragment_mod", ($"mods/{fragmentPath}", System.Text.Encoding.UTF8.GetBytes(replacementXml)));

        using (var vfsForRead = GameVfs.OpenForOriginalsOnly(_install, names))
        {
            PatchBuilder.Build(_install, [mod], vfsForRead.ReadOriginal);
        }

        var patchIndex = FatArchive.Read(_install.PatchFat);
        var entry = patchIndex.Entries.First(e => e.Hash == container.Hash);
        using var rebuilt = DuniaArchive.Open(_install.PatchFat);
        FcbObject rebuiltContainer = FcbDocument.Deserialize(rebuilt.Read(entry));

        // Located by its marker value, not by re-looking-up the old id string: a fragment's id
        // derives from its own content, and the hand-built replacement above carries no identity, so
        // the replaced slot's id ceases to exist - that's correct, content-derived behavior. The
        // fragment count dropping by exactly one pins that it replaced in place rather than appended.
        FcbObject? spliced = TestSupport.FindNodeWithValue(rebuiltContainer, 0xDEADBEEF);
        Assert.NotNull(spliced);
        Assert.Equal([0x2A, 0x00, 0x00, 0x00], spliced.Values[0xDEADBEEF]);
        Assert.Equal(vanillaFragmentCount - 1, FcbFragments.List(rebuiltContainer).Count);
    }

    /// <summary>
    /// A staged fragment id that matches nothing in the vanilla container isn't a stale override - it's
    /// a mod adding a genuinely new entity (e.g. a new vehicle) that never existed in vanilla to begin
    /// with. Covers the same path <see cref="FcbAssemblerTests"/> exercises directly, but end to end
    /// through a real build: <see cref="FragmentMerge.Resolve"/>'s empty-ancestor handling feeding
    /// <see cref="FcbAssembler.Apply"/>'s append.
    /// </summary>
    [Fact]
    public void A_fragment_id_with_no_vanilla_match_is_added_to_the_container_instead_of_erroring()
    {
        if (_install is null) return;

        NameDatabase names = TestSupport.LoadNames();
        VfsFile container;
        int originalChildCount;
        using (var vfs = GameVfs.Load(_install, names))
        {
            VfsFile fragment = vfs.Files.Values.First(f => TestSupport.IsFcbFragment(f) && f.NameIsKnown);
            container = vfs.Files[fragment.ContainerHash!.Value];
            originalChildCount = FcbDocument.Deserialize(vfs.ReadOriginal((uint)container.Hash)!).Children.Count;
        }

        // EntityLibraryGroup
        var addition = new FcbObject { TypeHash = 0xE0BDB3DB };
        addition.Values.Add(0xDEADBEEF, [0x2A, 0x00, 0x00, 0x00]);
        string additionXml = FcbXml.ToXml(addition, FcbClassDefinitions.Empty);

        string newFragmentPath = $"{container.Path}\\does_not_exist_in_vanilla.xml";
        var mod = MakeZipMod("add_mod", ($"mods/{newFragmentPath}", System.Text.Encoding.UTF8.GetBytes(additionXml)));

        using (var vfsForRead = GameVfs.OpenForOriginalsOnly(_install, names))
        {
            PatchBuilder.Build(_install, [mod], vfsForRead.ReadOriginal);
        }

        var patchIndex = FatArchive.Read(_install.PatchFat);
        var entry = patchIndex.Entries.First(e => e.Hash == container.Hash);
        using var rebuilt = DuniaArchive.Open(_install.PatchFat);
        FcbObject rebuiltContainer = FcbDocument.Deserialize(rebuilt.Read(entry));

        Assert.Equal(originalChildCount + 1, rebuiltContainer.Children.Count);
        FcbObject added = rebuiltContainer.Children[^1];
        Assert.Equal(0xE0BDB3DBu, added.TypeHash);
        Assert.Equal([0x2A, 0x00, 0x00, 0x00], added.Values[0xDEADBEEF]);
    }

    /// <summary>
    /// Two mods editing different, non-adjacent parts of the same fragment both survive in the built
    /// patch, instead of the second one silently clobbering the first's edit.
    /// </summary>
    [Fact]
    public void Two_mods_editing_different_children_of_the_same_fragment_both_survive_the_build()
    {
        if (_install is null) return;

        NameDatabase names = TestSupport.LoadNames();
        VfsFile container;
        string fragmentId;
        FcbObject vanillaFragment;
        using (var vfs = GameVfs.Load(_install, names))
        {
            VfsFile fragment = vfs.Files.Values.First(f => TestSupport.IsFcbFragment(f) && f.NameIsKnown);
            container = vfs.Files[fragment.ContainerHash!.Value];
            fragmentId = fragment.FragmentId!;

            FcbObject baseTree = FcbDocument.Deserialize(vfs.ReadOriginal((uint)container.Hash)!);
            vanillaFragment = FcbFragments.Find(baseTree, fragmentId)!;
        }
        if (TestSupport.TwoDistantEditPaths(vanillaFragment) is not { } paths)
        {
            // Fixture too small to prove non-overlapping edits safely
            return;
        }

        string fragmentPath = $"{container.Path}\\{fragmentId}";
        var modA = MakeZipMod("fragment_mod_a",
            ($"mods/{fragmentPath}", TestSupport.RenderWithValueSetAt(vanillaFragment, paths.A, 0xAAAA0001, [0x01, 0x00, 0x00, 0x00])));
        var modB = MakeZipMod("fragment_mod_b",
            ($"mods/{fragmentPath}", TestSupport.RenderWithValueSetAt(vanillaFragment, paths.B, 0xAAAA0002, [0x02, 0x00, 0x00, 0x00])));

        using (var vfsForRead = GameVfs.OpenForOriginalsOnly(_install, names))
        {
            PatchBuilder.Build(_install, [modA, modB], vfsForRead.ReadOriginal, FcbClassDefinitions.Empty);
        }

        var patchIndex = FatArchive.Read(_install.PatchFat);
        var entry = patchIndex.Entries.First(e => e.Hash == container.Hash);
        using var rebuilt = DuniaArchive.Open(_install.PatchFat);
        FcbObject rebuiltContainer = FcbDocument.Deserialize(rebuilt.Read(entry));

        // Both edits preserve the fragment's identity fields, so the same id resolves in the rebuilt tree.
        FcbObject rebuiltFragment = FcbFragments.Find(rebuiltContainer, fragmentId)!;
        Assert.Equal([0x01, 0x00, 0x00, 0x00], TestSupport.NodeAt(rebuiltFragment, paths.A).Values[0xAAAA0001]);
        Assert.Equal([0x02, 0x00, 0x00, 0x00], TestSupport.NodeAt(rebuiltFragment, paths.B).Values[0xAAAA0002]);
    }

    /// <summary>
    /// <c>jackall-cli mod build</c> has nobody to ask when two mods collide inside one fragment, so
    /// <c>resolveFragmentConflictsWithLoadOrder</c> keeps the higher-priority layer's value and records
    /// the collision on <see cref="BuildResult.Conflicts"/> instead of failing.
    /// </summary>
    [Fact]
    public void Lenient_mode_resolves_a_genuine_fragment_conflict_with_load_order_and_reports_it()
    {
        if (_install is null || MakeFieldClash() is not { } clash) return;

        BuildResult result = Build(true, clash.Mod("mod_a", clash.Field, 1), clash.Mod("mod_b", clash.Field, 2));

        ModConflict conflict = Assert.Single(result.Conflicts);
        Assert.Equal(clash.FragmentId, conflict.FragmentId, ignoreCase: true);
        // The id alone names one entity of one container; the report has to say which container.
        Assert.Equal(clash.Container.Path, conflict.Container, ignoreCase: true);
        Assert.Equal("mod_b", conflict.WinningLayer);
        Assert.Contains("mod_a", conflict.OverruledLayers);
        Assert.Equal(2, clash.RebuiltValue(_install, clash.Field));
    }

    [Fact]
    public void Two_mods_changing_one_field_differently_stop_the_build_and_say_how_to_settle_it()
    {
        if (_install is null || MakeFieldClash() is not { } clash) return;

        var ex = Assert.Throws<InvalidDataException>(
            () => Build(false, clash.Mod("mod_a", clash.Field, 1), clash.Mod("mod_b", clash.Field, 2)));

        Assert.Contains("'mod_b' and 'mod_a'", ex.Message);
        Assert.Contains("workspace", ex.Message);
    }

    [Fact]
    public void The_workspace_settles_a_conflict_between_two_mods_with_its_own_value()
    {
        if (_install is null || MakeFieldClash() is not { } clash) return;

        Build(false, clash.Mod("mod_a", clash.Field, 1), clash.Mod("mod_b", clash.Field, 2),
            clash.Workspace(clash.Field, 3));

        Assert.Equal(3, clash.RebuiltValue(_install, clash.Field));
    }

    [Fact]
    public void A_workspace_that_leaves_the_conflicting_field_alone_does_not_settle_it()
    {
        if (_install is null || MakeFieldClash() is not { } clash) return;

        Assert.Throws<InvalidDataException>(() => Build(false, clash.Mod("mod_a", clash.Field, 1),
            clash.Mod("mod_b", clash.Field, 2), clash.Workspace(clash.OtherField, 3)));
    }

    [Fact]
    public void A_workspace_applied_before_a_mod_does_not_settle_that_mods_conflict()
    {
        if (_install is null || MakeFieldClash() is not { } clash) return;

        Assert.Throws<InvalidDataException>(() => Build(false, clash.Mod("mod_a", clash.Field, 1),
            clash.Workspace(clash.Field, 3), clash.Mod("mod_b", clash.Field, 2)));
    }

    [Fact]
    public void The_workspace_wins_over_a_mod_on_the_same_field()
    {
        if (_install is null || MakeFieldClash() is not { } clash) return;

        Build(false, clash.Mod("mod_a", clash.Field, 1), clash.Workspace(clash.Field, 3));

        Assert.Equal(3, clash.RebuiltValue(_install, clash.Field));
    }

    [Fact]
    public void A_fragment_saved_with_a_byte_order_mark_still_builds()
    {
        if (_install is null || MakeFieldClash() is not { } clash) return;

        Build(false, clash.Mod("bom_mod", clash.Field, 4, byteOrderMark: true));

        Assert.Equal(4, clash.RebuiltValue(_install, clash.Field));
    }

    private BuildResult Build(bool lenient, params IModLayer[] layers)
    {
        using var vfsForRead = GameVfs.OpenForOriginalsOnly(_install!, TestSupport.LoadNames());
        return PatchBuilder.Build(_install!, layers, vfsForRead.ReadOriginal, resolveFragmentConflictsWithLoadOrder: lenient);
    }

    /// <summary>Two existing fields of one object in the first named fragment, for layers to set, or
    /// null when it has none. Identity fields are left alone so the fragment's id survives.</summary>
    private FieldClash? MakeFieldClash()
    {
        using var vfs = GameVfs.Load(_install!, TestSupport.LoadNames());
        VfsFile fragment = vfs.Files.Values.First(f => TestSupport.IsFcbFragment(f) && f.NameIsKnown);
        VfsFile container = vfs.Files[fragment.ContainerHash!.Value];
        FcbObject vanilla = FcbFragments.Find(FcbDocument.Deserialize(vfs.ReadOriginal((uint)container.Hash)!), fragment.FragmentId!)!;
        return TwoFields(vanilla, []) is { } found
            ? new FieldClash(this, container, fragment.FragmentId!, vanilla, found.Path, found.Fields[0], found.Fields[1])
            : null;
    }

    /// <summary>The first object, depth first, with two fields that aren't identity fields.</summary>
    private static (int[] Path, uint[] Fields)? TwoFields(FcbObject node, int[] path)
    {
        uint[] fields = [.. node.Values.Keys.Where(k => k != WorldHashes.HidName && k != WorldHashes.DisEntityId)];
        if (fields.Length >= 2)
        {
            return (path, fields);
        }
        for (int i = 0; i < node.Children.Count; i++)
        {
            if (TwoFields(node.Children[i], [.. path, i]) is { } found)
            {
                return found;
            }
        }
        return null;
    }

    private sealed record FieldClash(PatchBuilderTests Owner, VfsFile Container, string FragmentId, FcbObject Vanilla,
        int[] Target, uint Field, uint OtherField)
    {
        private string FragmentPath => $"{Container.Path}\\{FragmentId}";

        private byte[] With(uint field, byte value) => TestSupport.RenderWithValueSetAt(Vanilla, Target, field, [value, 0, 0, 0]);

        public IModLayer Mod(string name, uint field, byte value, bool byteOrderMark = false)
            => Owner.MakeZipMod(name, ($"mods/{FragmentPath}", byteOrderMark ? [0xEF, 0xBB, 0xBF, .. With(field, value)] : With(field, value)));

        public IModLayer Workspace(uint field, byte value)
        {
            string root = System.IO.Path.Combine(Owner._sandbox, "workspace");
            string file = System.IO.Path.Combine(root, "mods", FragmentPath);
            Directory.CreateDirectory(System.IO.Path.GetDirectoryName(file)!);
            File.WriteAllBytes(file, With(field, value));
            return new FolderModLayer(root, "workspace") { IsWorkspace = true };
        }

        /// <summary>The field's first byte in the patch the last build wrote.</summary>
        public byte RebuiltValue(GameInstall install, uint field)
        {
            var entry = FatArchive.Read(install.PatchFat).Entries.First(e => e.Hash == Container.Hash);
            using var rebuilt = DuniaArchive.Open(install.PatchFat);
            FcbObject fragment = FcbFragments.Find(FcbDocument.Deserialize(rebuilt.Read(entry)), FragmentId)!;
            return TestSupport.NodeAt(fragment, Target).Values[field][0];
        }
    }

    /// <summary>A layer that addressed the container by hash has no path to recover a name from, so
    /// the conflict reports the same synthetic spelling the override was staged under.</summary>
    [Fact]
    public void A_conflict_in_a_hash_addressed_container_reports_the_synthetic_container_path()
    {
        if (_install is null) return;

        NameDatabase names = TestSupport.LoadNames();
        VfsFile container;
        string fragmentId;
        FcbObject vanillaFragment;
        using (var vfs = GameVfs.Load(_install, names))
        {
            VfsFile fragment = vfs.Files.Values.First(f => TestSupport.IsFcbFragment(f) && f.NameIsKnown);
            container = vfs.Files[fragment.ContainerHash!.Value];
            fragmentId = fragment.FragmentId!;
            vanillaFragment = FcbFragments.Find(
                FcbDocument.Deserialize(vfs.ReadOriginal((uint)container.Hash)!), fragmentId)!;
        }

        int[] targetPath = vanillaFragment.Values.Count > 0 ? [] : [0];
        uint existingHash = TestSupport.NodeAt(vanillaFragment, targetPath).Values.Keys.FirstOrDefault(
            k => k != WorldHashes.HidName && k != WorldHashes.DisEntityId);
        // Fixture has nothing existing to collide on
        if (existingHash == 0) return;

        string hashAddressedPath = $"_hash\\{container.Hash:x8}.fcb\\{fragmentId}";
        var modA = MakeZipMod("mod_a", ($"mods/{hashAddressedPath}",
            TestSupport.RenderWithValueSetAt(vanillaFragment, targetPath, existingHash, [0x01, 0x00, 0x00, 0x00])));
        var modB = MakeZipMod("mod_b", ($"mods/{hashAddressedPath}",
            TestSupport.RenderWithValueSetAt(vanillaFragment, targetPath, existingHash, [0x02, 0x00, 0x00, 0x00])));

        BuildResult result;
        using (var vfsForRead = GameVfs.OpenForOriginalsOnly(_install, names))
        {
            result = PatchBuilder.Build(_install, [modA, modB], vfsForRead.ReadOriginal,
                resolveFragmentConflictsWithLoadOrder: true);
        }

        ModConflict conflict = Assert.Single(result.Conflicts);
        Assert.Equal($"_hash\\{container.Hash:x8}.fcb", conflict.Container);
    }

    [Fact]
    public void A_differing_whole_file_copy_is_reported_but_an_identical_one_is_not()
    {
        if (_install is null) return;

        const string path = "engine/gamemodes/gamemodesconfig.xml";
        var first = MakeZipMod("first", ($"mods/{path}", "first"u8.ToArray()));
        var same = MakeZipMod("same", ($"mods/{path}", "second"u8.ToArray()));
        var second = MakeZipMod("second", ($"mods/{path}", "second"u8.ToArray()));

        BuildResult result = PatchBuilder.Build(_install, [first, same, second]);

        ModConflict conflict = Assert.Single(result.Conflicts);
        Assert.Equal(ConflictKind.File, conflict.Kind);
        Assert.Equal(path.Replace('/', '\\'), conflict.Container, ignoreCase: true);
        Assert.Equal("second", conflict.WinningLayer);
        Assert.Equal(["first"], conflict.OverruledLayers);
    }

    /// <summary>
    /// A fragment replaces its entry in another layer's whole-file copy even when that layer is later.
    /// Entries the copy left vanilla, or edited the same way, lose nothing.
    /// </summary>
    [Fact]
    public void A_fragment_over_an_entry_a_whole_file_copy_changed_is_reported_as_overlaid()
    {
        if (_install is null) return;

        NameDatabase names = TestSupport.LoadNames();
        VfsFile container;
        string[] ids;
        byte[] vanillaBytes;
        using (var vfs = GameVfs.Load(_install, names))
        {
            VfsFile fragment = vfs.Files.Values.First(f => TestSupport.IsFcbFragment(f) && f.NameIsKnown);
            container = vfs.Files[fragment.ContainerHash!.Value];
            ids = [.. vfs.Files.Values
                .Where(f => TestSupport.IsFcbFragment(f) && f.ContainerHash == fragment.ContainerHash)
                .Select(f => f.FragmentId!)
                .Take(3)];
            vanillaBytes = vfs.ReadOriginal((uint)container.Hash)!;
        }
        string editedId = ids[0], untouchedId = ids[1], sameId = ids[2];

        FcbObject vanillaTree = FcbDocument.Deserialize(vanillaBytes);
        byte[] Edited(string id, byte value) => TestSupport.RenderWithValueSetAt(
            FcbFragments.Find(vanillaTree, id)!, [], 0xAAAA0001, [value, 0x00, 0x00, 0x00]);

        IContainerSplitter splitter = ContainerFormats.For(container.Path, FcbClassDefinitions.Empty);
        string Canonical(string id, byte value) => splitter.Canonicalize(id, System.Text.Encoding.UTF8.GetString(Edited(id, value)));
        byte[] copy = splitter.Apply(vanillaBytes, new Dictionary<string, string>
        {
            [editedId] = Canonical(editedId, 0x01),
            [sameId] = Canonical(sameId, 0x02),
        });

        var fragmentMod = MakeZipMod("fragment_mod",
            ($"mods/{container.Path}\\{editedId}", Edited(editedId, 0x02)),
            ($"mods/{container.Path}\\{untouchedId}", Edited(untouchedId, 0x02)),
            ($"mods/{container.Path}\\{sameId}", Edited(sameId, 0x02)));
        var wholeFileMod = MakeZipMod("whole_file_mod", ($"mods/{container.Path}", copy));

        BuildResult result;
        using (var vfsForRead = GameVfs.OpenForOriginalsOnly(_install, names))
        {
            result = PatchBuilder.Build(_install, [fragmentMod, wholeFileMod], vfsForRead.ReadOriginal);
        }

        ModConflict conflict = Assert.Single(result.Conflicts);
        Assert.Equal(ConflictKind.Overlaid, conflict.Kind);
        Assert.Equal(editedId, conflict.FragmentId, ignoreCase: true);
        Assert.Equal("fragment_mod", conflict.WinningLayer);
        Assert.Equal(["whole_file_mod"], conflict.OverruledLayers);
    }

    /// <summary>A mod shipping the action maps whole and one shipping a single action map of them
    /// both keep their binding, because the section lands on the whole copy.</summary>
    [Fact]
    public void An_action_map_section_lands_on_another_layers_whole_copy()
    {
        if (_install is null) return;

        const string path = @"config\inputactionmapcommon.xml";
        InputConfigContainerSplitter splitter = InputConfigContainerSplitter.Instance;
        BuildResult result;
        using (var vfs = GameVfs.OpenForOriginalsOnly(_install, TestSupport.LoadNames()))
        {
            byte[] vanilla = vfs.ReadOriginal(NameHash.Compute(path))!;
            byte[] wholeCopy = splitter.Apply(vanilla, new Dictionary<string, string>
            {
                ["common_gameplay.xml"] = InputConfigSplitterTests.WithChild(
                    vanilla, "common_gameplay.xml", InputConfigSplitterTests.Binding("kb:l", "toggle_flashlight")),
            });
            var wholeFileMod = MakeZipMod("whole_file_mod", ($"mods/{path}", wholeCopy));
            var sectionMod = MakeZipMod("section_mod", ($"mods/{path}\\common_in_vehicle.xml",
                System.Text.Encoding.UTF8.GetBytes(InputConfigSplitterTests.WithChild(
                    vanilla, "common_in_vehicle.xml", InputConfigSplitterTests.Binding("kb:v", "active_camerathird")))));

            result = PatchBuilder.Build(_install, [sectionMod, wholeFileMod], vfs.ReadOriginal);
        }

        FatEntry entry = FatArchive.Read(_install.PatchFat).Entries.First(e => e.Hash == NameHash.Compute(path));
        using var rebuilt = DuniaArchive.Open(_install.PatchFat);
        IContainerTree built = splitter.Open(rebuilt.Read(entry));
        Assert.Contains("toggle_flashlight", built.Extract("common_gameplay.xml"));
        Assert.Contains("active_camerathird", built.Extract("common_in_vehicle.xml"));
        Assert.Empty(result.Conflicts);
    }

    [Fact]
    public void A_GameVfs_kept_open_across_two_builds_can_still_read_the_patch_archive_afterward()
    {
        if (_install is null) return;

        // Mirrors MainViewModel: one GameVfs, loaded once, never disposed between builds - exactly the
        // shape that crashed in practice with EndOfStreamException (Windows NTFS quirk: once
        // PatchBuilder.Build replaces patch.dat/.fat, this GameVfs's own "patch" DuniaArchive handle
        // isn't just stale, it throws on the next read landing there - see DuniaArchive.Open's remarks).
        NameDatabase names = TestSupport.LoadNames();
        using var vfs = GameVfs.Load(_install, names);

        VfsFile fragment = vfs.Files.Values.First(f => TestSupport.IsFcbFragment(f) && f.NameIsKnown);
        VfsFile container = vfs.Files[fragment.ContainerHash!.Value];

        // First build: no mods, just replaces patch.dat/.fat once so the "GameVfs's archive handle
        // needs re-opening" condition actually exists before the real test below.
        PatchBuilder.Build(_install, [], vfs.ReadOriginal);
        vfs.ReloadRewrittenArchives();

        // Second build: a fragment override whose container lives in "patch" - the only archive this
        // fixture mounts, so readArchiveOriginal has no choice but to read through the handle the
        // first build just invalidated. Without ReloadRewrittenArchives above, this throws.
        var replacement = new FcbObject { TypeHash = 0xE0BDB3DB };
        replacement.Values.Add(0xDEADBEEF, [0x01, 0x02, 0x03, 0x04]);
        string xml = FcbXml.ToXml(replacement, FcbClassDefinitions.Empty);
        string fragmentPath = $"{container.Path}\\{fragment.FragmentId}";
        var mod = MakeZipMod("fragment_mod_2", ($"mods/{fragmentPath}", System.Text.Encoding.UTF8.GetBytes(xml)));

        BuildResult result = PatchBuilder.Build(_install, [mod], vfs.ReadOriginal);
        Assert.True(result.TotalEntries > 0);
    }

    /// <summary>
    /// <see cref="GameVfs.ReadOriginal"/> has to stay the true vanilla ancestor even for a container
    /// whose only archive-provided home is "patch" - the one archive a deploy actually rewrites.
    /// Before <see cref="GameVfs.ReadOriginal"/> started preferring <c>install.VanillaPatchFat</c>/
    /// <c>.Dat</c>, a second deploy's fragment merge (and, in JackAll.App, the XML editor's "differs
    /// from vanilla" highlight) would silently diff against the *first* deploy's own output instead -
    /// so editing the exact same field twice would stop showing as changed the second time, and a
    /// three-way fragment merge across two mods sharing that container would use the wrong ancestor.
    /// </summary>
    [Fact]
    public void ReadOriginal_still_returns_true_vanilla_for_a_patch_resident_container_after_a_deploy()
    {
        if (_install is null) return;

        NameDatabase names = TestSupport.LoadNames();
        using var vfs = GameVfs.Load(_install, names);

        VfsFile fragment = vfs.Files.Values.First(f => TestSupport.IsFcbFragment(f) && f.NameIsKnown);
        VfsFile container = vfs.Files[fragment.ContainerHash!.Value];
        byte[] trueVanillaContainer = vfs.ReadOriginal((uint)container.Hash)!;

        // A real, content-changing deploy this time (unlike the empty-mods build above) - this is what
        // actually reproduces the bug: the live patch.dat on disk now differs from vanilla for this
        // exact hash.
        var replacement = new FcbObject { TypeHash = 0xE0BDB3DB };
        replacement.Values.Add(0xDEADBEEF, [0xAA, 0xBB, 0xCC, 0xDD]);
        string xml = FcbXml.ToXml(replacement, FcbClassDefinitions.Empty);
        string fragmentPath = $"{container.Path}\\{fragment.FragmentId}";
        var mod = MakeZipMod("fragment_mod_vanilla_check", ($"mods/{fragmentPath}", System.Text.Encoding.UTF8.GetBytes(xml)));

        PatchBuilder.Build(_install, [mod], vfs.ReadOriginal);
        vfs.ReloadRewrittenArchives();

        // Sanity check that the deploy actually changed this container - otherwise the assertion below
        // would trivially pass without exercising the bug at all.
        Assert.NotEqual(trueVanillaContainer, vfs.Read(container.Hash));

        Assert.Equal(trueVanillaContainer, vfs.ReadOriginal((uint)container.Hash));
    }

    [Fact]
    public void Staging_a_fragment_override_for_an_already_memoized_noncacheable_container_does_not_crash()
    {
        if (_install is null) return;

        NameDatabase names = TestSupport.LoadNames();

        // GameVfs.Load's default includeFragments:true runs GameVfs.MergeFragments once, with no
        // layers - this memoizes every .fcb container's fragment structure (see GameVfs._fragmentMemo)
        // *without* any override in play, including this fixture's own containers, which all live in
        // "patch" - the one archive GameVfs never writes to its persisted GameCache (see
        // GameVfs._archiveIsVolatile), because this fixture's constructor mounts the fixture directly
        // as install.PatchFat/.Dat.
        using var vfs = GameVfs.Load(_install, names);

        VfsFile fragment = vfs.Files.Values.First(f => TestSupport.IsFcbFragment(f) && f.NameIsKnown);
        VfsFile container = vfs.Files[fragment.ContainerHash!.Value];
        // Sanity: confirms the non-cacheable setup above.
        Assert.Equal("patch", container.SourceName);

        string workspaceDir = Path.Combine(_sandbox, "workspace");
        Directory.CreateDirectory(workspaceDir);
        var workspace = new FolderModLayer(workspaceDir, "workspace");

        var replacement = new FcbObject { TypeHash = 0xE0BDB3DB };
        replacement.Values.Add(0xDEADBEEF, [0x09, 0x08, 0x07, 0x06]);
        string xml = FcbXml.ToXml(replacement, FcbClassDefinitions.Empty);
        workspace.Stage(NameHash.Compute(fragment.Path), fragment.Path, "xml", System.Text.Encoding.UTF8.GetBytes(xml));

        // Before the fix: KeyNotFoundException. MergeFragments' pass 1 skipped this container via a
        // stale-but-still-matching memo hit (its SourceKind/SourceName never changed), while pass 3 is
        // forced past its own memo shortcut the moment hasOverrides flips to true for it - and finds
        // neither GameCache (never populated - not cacheable) nor the `uncached` dictionary (pass 1
        // never queued it) has an entry for it.
        vfs.Rebuild([workspace]);

        VfsFile overridden = vfs.Files[fragment.Hash];
        Assert.True(overridden.IsOverriding);
        Assert.Equal(xml, System.Text.Encoding.UTF8.GetString(vfs.Read(fragment.Hash)));
    }

    [Fact]
    public void A_plugins_only_layer_leaves_the_archive_vanilla_and_populates_bin_plugins()
    {
        if (_install is null) return;

        byte[] originalDat = File.ReadAllBytes(_install.PatchDat);
        string deployed = Path.Combine(_sandbox, "bin", "plugins", "foo.dll");
        var mod = MakeZipMod("p", ("plugins/foo.dll", "plugin bytes"u8.ToArray()));

        var result = PatchBuilder.Build(_install, [mod]);

        // The load-bearing half: nothing under plugins\ may leak into the archive.
        Assert.Equal(originalDat, File.ReadAllBytes(_install.PatchDat));
        Assert.Equal(0, result.AddedEntries);
        Assert.Equal(1, result.Plugins.Deployed);
        Assert.True(File.Exists(deployed));

        mod.Enabled = false;
        Assert.Equal(1, PatchBuilder.Build(_install, [mod]).Plugins.Removed);
        Assert.False(File.Exists(deployed));
    }

    /// <summary>
    /// A localization patch document expands into fragments that exist only in memory, so it is the
    /// one container whose name has to be recoverable from something other than a staged file. Get
    /// that wrong and the build reaches for the `.fcb` splitter and dies on the signature.
    /// </summary>
    [Fact]
    public void A_localization_patch_renames_one_string_and_leaves_the_rest_of_the_table_alone()
    {
        if (_install is null) return;

        static IReadOnlyList<OasisStringEdit> Table(byte[] rml)
            => [.. StringTableContainerSplitter.Strings(RmlDocument.Deserialize(rml))];

        const string table = @"languages\english\oasisstrings.rml";
        var renamed = new OasisStringEdit("Items", "dart_rifle", "VSS Vintorez");
        var mod = MakeZipMod("localized", ($"mods/{OasisStringsPatch.PatchPathOf(table)}",
            System.Text.Encoding.UTF8.GetBytes(OasisStringsPatch.Render([renamed]))));

        uint tableHash = NameHash.Compute(table);
        IReadOnlyList<OasisStringEdit> before;
        // The originals are all this needs, and they come off the archives - no merged file index,
        // no container decode.
        using (var vfs = GameVfs.OpenForOriginalsOnly(_install, NameDatabase.LoadFrom([])))
        {
            before = Table(vfs.ReadOriginal(tableHash)!);
            PatchBuilder.Build(_install, [mod], vfs.ReadOriginal);
        }

        using var rebuilt = DuniaArchive.Open(_install.PatchFat);
        IReadOnlyList<OasisStringEdit> after = Table(rebuilt.Read(tableHash));

        // Changed() sees no removals, so the count pins that half.
        Assert.Equal(before.Count, after.Count);
        Assert.Equal([renamed], OasisStringsPatch.Changed(after, before));
    }

    [Theory]
    [InlineData(false)]
    [InlineData(true)]
    public void A_localization_patch_saved_with_a_byte_order_mark_still_applies(bool inWorkspaceFolder)
    {
        if (_install is null) return;

        const string table = @"languages\english\oasisstrings.rml";
        var renamed = new OasisStringEdit("Items", "dart_rifle", "VSS Vintorez");
        byte[] content = [0xEF, 0xBB, 0xBF, .. System.Text.Encoding.UTF8.GetBytes(OasisStringsPatch.Render([renamed]))];
        string patchPath = OasisStringsPatch.PatchPathOf(table);
        IModLayer mod;
        if (inWorkspaceFolder)
        {
            string file = Path.Combine(_sandbox, "workspace_bom", "mods", patchPath);
            Directory.CreateDirectory(Path.GetDirectoryName(file)!);
            File.WriteAllBytes(file, content);
            mod = new FolderModLayer(Path.Combine(_sandbox, "workspace_bom"), "workspace") { IsWorkspace = true };
        }
        else
        {
            mod = MakeZipMod("localized_bom", ($"mods/{patchPath}", content));
        }

        uint tableHash = NameHash.Compute(table);
        using (var vfs = GameVfs.OpenForOriginalsOnly(_install, NameDatabase.LoadFrom([])))
        {
            PatchBuilder.Build(_install, [mod], vfs.ReadOriginal);
        }

        using var rebuilt = DuniaArchive.Open(_install.PatchFat);
        Assert.Contains(renamed, StringTableContainerSplitter.Strings(RmlDocument.Deserialize(rebuilt.Read(tableHash))));
    }

    [Fact]
    public void Content_outside_the_mods_folder_contributes_nothing()
    {
        if (_install is null) return;

        byte[] vanilla = File.ReadAllBytes(_install.PatchDat);
        PatchBuilder.Build(_install,
            [MakeZipMod("root_layout", ("engine/gamemodes/gamemodesconfig.xml", "hello"u8.ToArray()))]);

        // The old root layout is gone, not grandfathered: a layer without mods\/plugins\ is empty.
        Assert.Equal(vanilla, File.ReadAllBytes(_install.PatchDat));
    }

    private ZipModLayer MakeZipMod(string name, params (string Path, byte[] Content)[] files)
    {
        string zipPath = Path.Combine(_sandbox, $"{name}.zip");
        if (File.Exists(zipPath)) File.Delete(zipPath);

        using (var zip = ZipFile.Open(zipPath, ZipArchiveMode.Create))
        {
            foreach ((string path, byte[] content) in files)
            {
                var entry = zip.CreateEntry(path);
                using var stream = entry.Open();
                stream.Write(content);
            }
        }
        return new ZipModLayer(zipPath);
    }

    private sealed class ThrowingModLayer : IModLayer
    {
        public string Name => "broken";
        public bool Enabled { get; set; } = true;
        public IReadOnlyCollection<uint> Hashes => [0xDEADBEEF];
        public byte[] Read(uint hash) => throw new IOException("simulated read failure");
        public string? PathOf(uint hash) => null;
        public IReadOnlyDictionary<uint, IReadOnlyList<FragmentOverride>> FragmentOverrides { get; } =
            new Dictionary<uint, IReadOnlyList<FragmentOverride>>();
        public IReadOnlyCollection<string> PluginPaths => [];
        public byte[] ReadPlugin(string pluginPath) => throw new KeyNotFoundException();
    }

    public void Dispose()
    {
        try
        {
            if (Directory.Exists(_sandbox)) Directory.Delete(_sandbox, recursive: true);
        }
        catch { /* temp dir cleanup is best-effort */ }
    }
}
