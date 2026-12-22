using System.IO.Compression;
using System.Text.Json;
using JackAll.Core;
using JackAll.Core.Format;
using JackAll.Core.Mods;
using JackAll.Core.Naming;
using JackAll.Core.Vfs;
using JackAll.ModInstaller;

namespace JackAll.Tests;

/// <summary>
/// A layer's shader files go into shadersobj.dat, rebuilt from a stock copy. The game folder here is
/// synthetic: a tiny patch pair and a tiny shadersobj pair (FAT flags 0, as retail's).
/// </summary>
public sealed class ShadersObjBuildTests : IDisposable
{
    private const string NamedShader = "engine/shaders/obj/h00/shadernumber_03f20200.pso";
    private const uint UnnamedShader = 0x0000d21f;

    private readonly string _root = Path.Combine(Path.GetTempPath(), "fc2mm-tests", Guid.NewGuid().ToString("N"));
    private readonly GameInstall _install;
    private readonly uint _namedHash = NameHash.Compute(NamedShader);

    public ShadersObjBuildTests()
    {
        Directory.CreateDirectory(Path.Combine(_root, "bin"));
        Directory.CreateDirectory(Path.Combine(_root, "Data_Win32"));
        File.WriteAllText(Path.Combine(_root, "bin", "FarCry2.exe"), "stub");
        string data = Path.Combine(_root, "Data_Win32");
        WritePair(Path.Combine(data, "patch"), FatArchive.RetailFlags, new() { [0x1000] = "patch-a"u8.ToArray() });
        WritePair(Path.Combine(data, "shadersobj"), 0, new()
        {
            [_namedHash] = "stock-named"u8.ToArray(),
            [UnnamedShader] = "stock-unnamed"u8.ToArray(),
            [0x00007a5d] = "stock-other"u8.ToArray(),
        });
        _install = GameInstall.TryOpen(_root, out _)!;
    }

    public void Dispose() => Directory.Delete(_root, recursive: true);

    [Fact]
    public void A_layer_shader_lands_in_shadersobj_and_not_in_patch()
    {
        var result = PatchBuilder.Build(_install, [Layer("m", ($"mods/{NamedShader}", "modded"u8.ToArray()))]);

        Assert.Equal(new ShadersObjResult(1, false), result.ShadersObj);
        Assert.Equal("modded"u8.ToArray(), ReadEntry(_install.ShadersObj.Fat, _install.ShadersObj.Dat, _namedHash));
        Assert.DoesNotContain(FatArchive.Read(_install.PatchFat).Entries, e => e.Hash == _namedHash);
        Assert.True(_install.ShadersObj.HasBackup);

        FatArchive shaders = FatArchive.Read(_install.ShadersObj.Fat);
        Assert.Equal(0u, shaders.Flags);
        Assert.Equal(3, shaders.Entries.Count);
        Assert.Equal(shaders.Entries.Select(e => e.Hash).Order(), shaders.Entries.Select(e => e.Hash));
        Assert.Equal("stock-other"u8.ToArray(), ReadEntry(_install.ShadersObj.Fat, _install.ShadersObj.Dat, 0x00007a5d));
    }

    [Fact]
    public void A_hash_folder_file_goes_where_the_stock_shadersobj_holds_its_hash()
    {
        PatchBuilder.Build(_install, [Layer("m",
            ($"mods/_hash/{UnnamedShader:x8}.pso", "u"u8.ToArray()),
            ($"mods/_hash/{0x1000:x8}.xml", "p"u8.ToArray()))]);

        Assert.Equal("u"u8.ToArray(), ReadEntry(_install.ShadersObj.Fat, _install.ShadersObj.Dat, UnnamedShader));
        Assert.Equal("p"u8.ToArray(), ReadEntry(_install.PatchFat, _install.PatchDat, 0x1000));
        Assert.DoesNotContain(FatArchive.Read(_install.PatchFat).Entries, e => e.Hash == UnnamedShader);
    }

    [Fact]
    public void A_named_obj10_path_routes_to_shadersobj()
    {
        const string path = "engine/shaders/obj10/h01/shadernumber_00000001.pso";
        PatchBuilder.Build(_install, [Layer("m", ($"mods/{path}", "new"u8.ToArray()))]);

        Assert.Contains(FatArchive.Read(_install.ShadersObj.Fat).Entries, e => e.Hash == NameHash.Compute(path));
    }

    [Fact]
    public void A_build_with_no_shader_leaves_shadersobj_alone_and_makes_no_backup()
    {
        byte[] dat = File.ReadAllBytes(_install.ShadersObj.Dat);

        var result = PatchBuilder.Build(_install, [Layer("m", ("mods/engine/other.xml", "x"u8.ToArray()))]);

        Assert.Equal(default, result.ShadersObj);
        Assert.False(_install.ShadersObj.HasBackup);
        Assert.Equal(dat, File.ReadAllBytes(_install.ShadersObj.Dat));
    }

    [Fact]
    public void Dropping_the_shader_layer_copies_the_stock_pair_back_once()
    {
        byte[] stockDat = File.ReadAllBytes(_install.ShadersObj.Dat);
        byte[] stockFat = File.ReadAllBytes(_install.ShadersObj.Fat);
        PatchBuilder.Build(_install, [Layer("m", ($"mods/{NamedShader}", "modded"u8.ToArray()))]);

        var second = PatchBuilder.Build(_install, []);
        Assert.Equal(new ShadersObjResult(0, true), second.ShadersObj);
        Assert.Equal(stockDat, File.ReadAllBytes(_install.ShadersObj.Dat));
        Assert.Equal(stockFat, File.ReadAllBytes(_install.ShadersObj.Fat));
        Assert.True(_install.ShadersObj.HasBackup);

        var third = PatchBuilder.Build(_install, []);
        Assert.Equal(default, third.ShadersObj);
    }

    [Fact]
    public void Two_layers_with_one_shader_keep_the_later_and_report_the_clash()
    {
        var result = PatchBuilder.Build(_install, [
            Layer("first", ($"mods/{NamedShader}", "one"u8.ToArray())),
            Layer("second", ($"mods/{NamedShader}", "two"u8.ToArray()))]);

        Assert.Equal("two"u8.ToArray(), ReadEntry(_install.ShadersObj.Fat, _install.ShadersObj.Dat, _namedHash));
        ModConflict conflict = Assert.Single(result.Conflicts);
        Assert.Equal(ConflictKind.File, conflict.Kind);
        Assert.Equal("second", conflict.WinningLayer);
    }

    [Fact]
    public void RestoreVanilla_restores_both_pairs()
    {
        byte[] stockPatch = File.ReadAllBytes(_install.PatchDat);
        byte[] stockShaders = File.ReadAllBytes(_install.ShadersObj.Dat);
        PatchBuilder.Build(_install, [Layer("m",
            ($"mods/{NamedShader}", "modded"u8.ToArray()), ("mods/_hash/00001000.xml", "p"u8.ToArray()))]);

        _install.RestoreVanilla();

        Assert.Equal(stockPatch, File.ReadAllBytes(_install.PatchDat));
        Assert.Equal(stockShaders, File.ReadAllBytes(_install.ShadersObj.Dat));
    }

    [Fact]
    public void A_GameVfs_kept_open_reads_shadersobj_after_a_build_and_a_restore_and_originals_stay_stock()
    {
        using var vfs = GameVfs.Load(_install, NameDatabase.LoadFrom([NamedShader]));

        PatchBuilder.Build(_install, [Layer("m", ($"mods/{NamedShader}", "modded"u8.ToArray()))], vfs.ReadOriginal);
        vfs.ReloadRewrittenArchives();

        Assert.Equal("modded"u8.ToArray(), vfs.Read(_namedHash));
        Assert.Equal("stock-named"u8.ToArray(), vfs.ReadOriginal(_namedHash));
        Assert.Equal("stock-other"u8.ToArray(), vfs.ReadOriginal(0x00007a5d));

        _install.RestoreVanilla();
        vfs.ReloadRewrittenArchives();

        Assert.Equal("stock-named"u8.ToArray(), vfs.Read(_namedHash));
        Assert.Equal("stock-named"u8.ToArray(), vfs.ReadOriginal(_namedHash));
    }

    [Fact]
    public void A_modded_shadersobj_with_no_backup_refuses_until_forced()
    {
        string list = Path.Combine(_root, "hashes.ini");
        File.WriteAllLines(list, [
            $"shadersobj.dat = {VanillaHashes.ComputeHash(_install.ShadersObj.Dat)}",
            $"shadersobj.fat = {VanillaHashes.ComputeHash(_install.ShadersObj.Fat)}",
        ]);
        VanillaHashes hashes = VanillaHashes.Load(list);
        File.AppendAllText(_install.ShadersObj.Dat, "tampered");
        IModLayer[] layers = [Layer("m", ($"mods/{NamedShader}", "modded"u8.ToArray()))];

        Assert.Throws<ShadersObjNotStockException>(() => PatchBuilder.Build(_install, layers, vanillaHashes: hashes));
        Assert.False(_install.ShadersObj.HasBackup);

        PatchBuilder.Build(_install, layers, vanillaHashes: hashes, force: true);
        Assert.True(_install.ShadersObj.HasBackup);
    }

    [Fact]
    public void CountIn_counts_the_staged_files_the_build_sends_to_shadersobj()
    {
        IModLayer layer = Layer("m",
            ($"mods/{NamedShader}", "a"u8.ToArray()),
            ($"mods/_hash/{UnnamedShader:x8}.pso", "b"u8.ToArray()),
            ("mods/_hash/00001000.xml", "c"u8.ToArray()));

        Assert.Equal(2, ShaderArchive.CountIn(layer, _install));
    }

    [Fact]
    public void The_build_payload_carries_the_shadersobj_fields()
    {
        string json = JsonSerializer.Serialize(
            new BuildPayload { ShadersObj = new ShadersObjPayload { Replaced = 4, Restored = false } },
            ModInstallerJson.Default.BuildPayload);

        Assert.Contains("\"shadersObj\":{\"replaced\":4,\"restored\":false}", json);
    }

    private ZipModLayer Layer(string name, params (string Path, byte[] Content)[] files)
    {
        string zipPath = Path.Combine(_root, $"{name}.zip");
        if (File.Exists(zipPath)) File.Delete(zipPath);
        using (var zip = ZipFile.Open(zipPath, ZipArchiveMode.Create))
        {
            foreach ((string path, byte[] content) in files)
            {
                using Stream stream = zip.CreateEntry(path).Open();
                stream.Write(content);
            }
        }
        return new ZipModLayer(zipPath);
    }

    private static void WritePair(string basePath, uint flags, Dictionary<uint, byte[]> files)
    {
        var entries = new List<FatEntry>();
        using (FileStream dat = File.Create(basePath + ".dat"))
        {
            foreach ((uint hash, byte[] content) in files)
            {
                entries.Add(new FatEntry(hash, dat.Position, content.Length, 0, CompressionScheme.None));
                dat.Write(content);
            }
        }
        FatArchive.FromEntries(entries, flags).Write(basePath + ".fat");
    }

    private static byte[] ReadEntry(string fat, string dat, uint hash)
    {
        FatEntry entry = FatArchive.Read(fat).Entries.Single(e => e.Hash == hash);
        using FileStream stream = File.OpenRead(dat);
        stream.Seek(entry.Offset, SeekOrigin.Begin);
        var bytes = new byte[entry.StoredSize];
        stream.ReadExactly(bytes);
        return bytes;
    }
}
