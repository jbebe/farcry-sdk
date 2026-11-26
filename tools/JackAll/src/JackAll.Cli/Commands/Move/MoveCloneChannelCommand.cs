using System.ComponentModel;
using JackAll.Cli.Infrastructure;
using JackAll.Core;
using JackAll.Core.Format.Move;
using JackAll.Core.Naming;
using Spectre.Console;
using Spectre.Console.Cli;

namespace JackAll.Cli.Commands.Move;

/// <summary>
/// Gives a new value of an enum channel, such as AnimalSpecies (27), a copy of every branch a donor
/// value has, playing the clips a map names instead of the donor's.
/// </summary>
public sealed class MoveCloneChannelCommand : CliCommand<MoveCloneChannelCommand.Settings>
{
    public sealed class Settings : CommandSettings
    {
        [CommandArgument(0, "<file.bin>")]
        [Description("The MOVE graph to add to.")]
        public string Input { get; init; } = null!;

        [CommandArgument(1, "<out.bin>")]
        [Description("Where to write the graph with the copies.")]
        public string Output { get; init; } = null!;

        [CommandOption("-c|--channel <N>")]
        [Description("The channel the branches test, 27 for AnimalSpecies.")]
        public int Channel { get; init; }

        [CommandOption("-f|--from <N>")]
        [Description("The value whose branches are copied.")]
        public int From { get; init; }

        [CommandOption("-t|--to <N>")]
        [Description("The value the copies test for.")]
        public int To { get; init; }

        [CommandOption("-m|--map <pairs.tsv>")]
        [Description("Tab-separated donor and new clip game paths; every clip the copies play has to be in it.")]
        public string Map { get; init; } = null!;
    }

    protected override int Run(Settings settings, CancellationToken cancellationToken)
    {
        MoveFile file = MoveCodec.Load(CliIO.ReadInput(settings.Input));
        CliIO.GuardNotOverwritingInput(settings.Input, settings.Output);
        if (ClipMap.Read(settings.Map) is not { } map)
        {
            return 1;
        }

        MoveChannelCloneResult result = MoveChannelClone.Clone(file, settings.Channel, settings.From, settings.To, map);
        AnsiConsole.MarkupLine(
            $"[grey]{settings.Input.EscapeMarkup()}[/]: {result.Branches} branches of value {settings.From} on channel "
            + $"{settings.Channel} copied to {settings.To}, {result.ClipsRemapped} clip references remapped");

        if (result.Unmapped.Count > 0)
        {
            NameDatabase names = BundledAssets.LoadNames();
            foreach (uint hash in result.Unmapped)
            {
                string path = names.TryResolve(hash, out string resolved) ? resolved : $"{hash:X8}";
                AnsiConsole.MarkupLine($"  [yellow]![/] still plays the donor's {path.EscapeMarkup()}");
            }
        }

        CliIO.WriteOutput(settings.Output, MoveCodec.Save(file));
        CliIO.ReportWrote(settings.Output);
        return result.Unmapped.Count == 0 ? 0 : 1;
    }
}
