using System.ComponentModel;
using JackAll.Cli.Infrastructure;
using JackAll.Tools.Audio;
using JackAll.Tools.Spk;
using Spectre.Console;
using Spectre.Console.Cli;

namespace JackAll.Cli.Commands.Spk;

/// <summary>Writes the samples of a Far Cry 3 sound bank, or of one random container in it, as .wav files.</summary>
public sealed class SpkFromFc3Command : CliCommand<SpkFromFc3Command.Settings>
{
    public sealed class Settings : CommandSettings
    {
        [CommandArgument(0, "<file.spk>")]
        [Description("A Far Cry 3 .spk (version 4).")]
        public string Input { get; init; } = null!;

        [CommandOption("-c|--container <id>")]
        [Description("A random container whose samples to write, e.g. 0x001a42a1 (default: every sample).")]
        public string? Container { get; init; }

        [CommandOption("-o|--out <dir>")]
        [Description("Output folder; each sample is written as <id>.wav.")]
        public string Out { get; init; } = null!;
    }

    protected override int Run(Settings settings, CancellationToken cancellationToken)
    {
        Fc3SpkBank bank = Fc3SpkBank.Parse(CliIO.ReadInput(settings.Input));
        Directory.CreateDirectory(settings.Out);
        foreach (uint id in bank.Samples(settings.Container is { } c ? SpkBank.ParseId(c) : null))
        {
            Fc3Sample sample = bank.Decode(id);
            string path = Path.Combine(settings.Out, $"{id:x8}.wav");
            File.WriteAllBytes(path, WavAudio.Write(sample.Samples, sample.Channels, sample.SampleRate));
            AnsiConsole.MarkupLine(
                $"  {id:x8}: {sample.Samples.Length / sample.Channels / (double)sample.SampleRate:0.00} s, {sample.SampleRate} Hz, {sample.Channels} ch");
        }
        CliIO.ReportWrote(settings.Out);
        return 0;
    }
}
