using System.ComponentModel;
using JackAll.Cli.Infrastructure;
using JackAll.Tools.Mab;
using Spectre.Console.Cli;

namespace JackAll.Cli.Commands.Mab;

/// <summary>Rewrites a Far Cry 3 animation bank's first clip as a Far Cry 2 bank.</summary>
public sealed class MabFromFc3Command : CliCommand<MabFromFc3Command.Settings>
{
    public sealed class Settings : CommandSettings
    {
        [CommandArgument(0, "<file.mab>")]
        [Description("A Far Cry 3 .mab (version 0x61).")]
        public string Input { get; init; } = null!;

        [CommandOption("-o|--out <file.mab>")]
        [Description("Output path (default: the input name with _fc2 added, next to it).")]
        public string? Out { get; init; }
    }

    protected override int Run(Settings settings, CancellationToken cancellationToken)
    {
        byte[] bank = Fc3MabConverter.ToFc2Bank(CliIO.ReadInput(settings.Input));
        string outPath = settings.Out
            ?? Path.Combine(Path.GetDirectoryName(Path.GetFullPath(settings.Input))!,
                Path.GetFileNameWithoutExtension(settings.Input) + "_fc2.mab");
        CliIO.WriteOutput(outPath, bank);
        CliIO.ReportWrote(outPath);
        return 0;
    }
}
