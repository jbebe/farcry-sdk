using System.ComponentModel;
using JackAll.Cli.Infrastructure;
using JackAll.Tools.Skeleton;
using Spectre.Console.Cli;

namespace JackAll.Cli.Commands.Skeleton;

/// <summary>Rewrites a Far Cry 3 rig as a Far Cry 2 one, bone for bone.</summary>
public sealed class SkeletonFromFc3Command : CliCommand<SkeletonFromFc3Command.Settings>
{
    public sealed class Settings : CommandSettings
    {
        [CommandArgument(0, "<file.skeleton>")]
        [Description("A Far Cry 3 .skeleton (file version 27).")]
        public string Input { get; init; } = null!;

        [CommandOption("-o|--out <file.skeleton>")]
        [Description("Output path.")]
        public string Out { get; init; } = null!;
    }

    protected override int Run(Settings settings, CancellationToken cancellationToken)
    {
        SkeletonFile rig = SkeletonFile.FromFc3(CliIO.ReadInput(settings.Input));
        CliIO.WriteOutput(settings.Out, rig.Write());
        CliIO.ReportWrote(settings.Out);
        return 0;
    }
}
