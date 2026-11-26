using JackAll.Core.Format;
using Spectre.Console;

namespace JackAll.Cli.Commands.Move;

/// <summary>A map of clips from old to new, read from tab-separated game path pairs, one per line.</summary>
internal static class ClipMap
{
    /// <summary>The map by path hash, or null after reporting a line that is not a pair.</summary>
    public static Dictionary<uint, uint>? Read(string path)
    {
        Dictionary<uint, uint> map = [];
        int line = 0;
        foreach (string row in File.ReadLines(path))
        {
            line++;
            if (row.Length == 0 || row.StartsWith('#'))
            {
                continue;
            }

            string[] parts = row.Split('\t');
            if (parts.Length < 2)
            {
                AnsiConsole.MarkupLine($"[red]![/] {path.EscapeMarkup()}:{line} is not a pair");
                return null;
            }

            map[NameHash.Compute(parts[0].Trim())] = NameHash.Compute(parts[1].Trim());
        }
        return map;
    }
}
