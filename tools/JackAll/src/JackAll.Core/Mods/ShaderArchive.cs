namespace JackAll.Core.Mods;

/// <summary>What a build did to <c>shadersobj.dat</c>: entries written from layers, or whether the stock
/// pair was copied back.</summary>
public readonly record struct ShadersObjResult(int Replaced, bool Restored)
{
    /// <summary>One sentence for what happened, or empty when the build left shadersobj.dat alone.</summary>
    public string Describe()
        => Replaced > 0 ? $"{Replaced:N0} shader file(s) written to shadersobj.dat"
            : Restored ? "shadersobj.dat put back to the original"
            : string.Empty;
}

/// <summary>
/// The engine reads compiled shaders from <c>shadersobj.dat</c> alone, never from <c>patch.dat</c>, so a
/// layer's shader files are written there instead.
/// </summary>
public static class ShaderArchive
{
    private static readonly string[] ShaderFolders = ["engine\\shaders\\obj\\", "engine\\shaders\\obj10\\"];

    /// <summary>Whether a layer file belongs in shadersobj.dat: a named path under a shader object
    /// folder, or any hash the stock shadersobj.fat holds.</summary>
    public static bool Owns(string? path, uint hash, IReadOnlySet<uint> stockHashes)
        => stockHashes.Contains(hash)
           || (path is not null && ShaderFolders.Any(f => path.StartsWith(f, StringComparison.OrdinalIgnoreCase)));

    /// <summary>How many of a layer's whole files <see cref="Owns"/> would send to shadersobj.dat.</summary>
    public static int CountIn(IModLayer layer, GameInstall install)
    {
        IReadOnlySet<uint> stock = install.StockShadersObjHashes;
        return layer.Hashes.Count(hash => Owns(layer.PathOf(hash), hash, stock));
    }

    /// <summary>Moves the shader entries out of <paramref name="replacements"/> and returns them.</summary>
    internal static Dictionary<uint, byte[]> Extract(
        Dictionary<uint, byte[]> replacements, IReadOnlyList<IModLayer> layers, IReadOnlySet<uint> stockHashes)
    {
        var shaders = new Dictionary<uint, byte[]>();
        foreach ((uint hash, byte[] bytes) in replacements.ToArray())
        {
            if (stockHashes.Contains(hash) || Owns(PathInLayers(layers, hash), hash, stockHashes))
            {
                shaders[hash] = bytes;
                replacements.Remove(hash);
            }
        }
        return shaders;
    }

    private static string? PathInLayers(IReadOnlyList<IModLayer> layers, uint hash)
        => layers.Select(l => l.PathOf(hash)).FirstOrDefault(p => p is not null);

    /// <summary>
    /// Brings shadersobj.dat in line with <paramref name="shaders"/>: rebuilt from the stock copy when
    /// there are any, the stock pair copied back when there are none and a copy exists, untouched
    /// otherwise.
    /// </summary>
    internal static ShadersObjResult Sync(
        GameInstall install, Dictionary<uint, byte[]> shaders, VanillaHashes? vanillaHashes, bool force)
    {
        if (shaders.Count > 0)
        {
            install.EnsureShadersVanillaBackup(vanillaHashes, force);
            ArchiveRewriter.Write(
                install.ShadersObj.VanillaFat, install.ShadersObj.VanillaDat,
                install.ShadersObj.Fat, install.ShadersObj.Dat, shaders);
            return new ShadersObjResult(shaders.Count, false);
        }
        return new ShadersObjResult(0, install.RestoreShadersObj());
    }
}
