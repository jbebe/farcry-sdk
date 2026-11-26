using System.ComponentModel;
using JackAll.Cli.Infrastructure;
using JackAll.Tools.Xbg;
using Spectre.Console;
using Spectre.Console.Cli;

namespace JackAll.Cli.Commands.Xbg;

/// <summary>Rewrites a Far Cry 3 mesh as a Far Cry 2 one.</summary>
public sealed class XbgFromFc3Command : CliCommand<XbgFromFc3Command.Settings>
{
    public sealed class Settings : CommandSettings
    {
        [CommandArgument(0, "<file.xbg>")]
        [Description("A Far Cry 3 .xbg (version 52.3).")]
        public string Input { get; init; } = null!;

        [CommandOption("-o|--out <file.xbg>")]
        [Description("Output path.")]
        public string Out { get; init; } = null!;

        [CommandOption("--material <path>")]
        [Description("A Far Cry 2 .xbm path for each of the mesh's materials, in order (default: Far Cry 3's, listed).")]
        public string[] Materials { get; init; } = [];
    }

    protected override int Run(Settings settings, CancellationToken cancellationToken)
    {
        XbgFile mesh = XbgFile.FromFc3(CliIO.ReadInput(settings.Input));
        if (settings.Materials.Length > 0)
        {
            if (settings.Materials.Length != mesh.Materials.Count)
            {
                throw new InvalidOperationException(
                    $"The mesh has {mesh.Materials.Count} materials and {settings.Materials.Length} were given.");
            }
            mesh.Materials = [.. settings.Materials];
        }
        foreach ((string material, int index) in mesh.Materials.Select((material, index) => (material, index)))
        {
            AnsiConsole.MarkupLine($"material {index}: {material.EscapeMarkup()}");
        }
        CliIO.WriteOutput(settings.Out, mesh.Write());
        CliIO.ReportWrote(settings.Out);
        return 0;
    }
}
