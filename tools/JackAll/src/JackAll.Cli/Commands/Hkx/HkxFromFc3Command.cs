using System.ComponentModel;
using JackAll.Cli.Infrastructure;
using JackAll.Tools.Hkx;
using Spectre.Console.Cli;

namespace JackAll.Cli.Commands.Hkx;

/// <summary>Rewrites a Far Cry 3 physics file, such as an animal's ragdoll, as a Far Cry 2 one.</summary>
public sealed class HkxFromFc3Command : CliCommand<HkxFromFc3Command.Settings>
{
    public sealed class Settings : CommandSettings
    {
        [CommandArgument(0, "<file.hkx>")]
        [Description("A Far Cry 3 .hkx (Havok 2010.2).")]
        public string Input { get; init; } = null!;

        [CommandOption("--template <file.hkx>")]
        [Description("A Far Cry 2 .hkx of the same kind, for the values Far Cry 3's file lacks: a ragdoll for a ragdoll.")]
        public string Template { get; init; } = null!;

        [CommandOption("-o|--out <file.hkx>")]
        [Description("Output path.")]
        public string Out { get; init; } = null!;
    }

    protected override int Run(Settings settings, CancellationToken cancellationToken)
    {
        HkxFile converted = HkxFromFc3.Convert(
            HkxFile.ParseFarCry3(CliIO.ReadInput(settings.Input)), HkxFile.Parse(CliIO.ReadInput(settings.Template)));
        CliIO.WriteOutput(settings.Out, converted.Write());
        CliIO.ReportWrote(settings.Out);
        return 0;
    }
}
