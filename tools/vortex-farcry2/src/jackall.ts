import { spawn } from 'child_process';
import * as path from 'path';

// Every piece of Far Cry 2 mod semantics - hashing a path to an archive entry, merging two mods' edits
// to the same .fcb, writing patch.dat - lives in JackAll and is reached from here. Its `mod` commands
// all take --json: one object on stdout, progress lines on stderr. The interfaces below cover the
// fields this extension reads, not the CLI's whole output.

interface Envelope {
  ok: boolean;
  error?: string;
}

export interface StatusResult extends Envelope {
  valid: boolean;
  hasVanillaBackup?: boolean;
  /** patch.dat looks modded and there is no backup to build from - a build has to refuse. */
  needsVanillaConfirmation?: boolean;
  /** shadersobj.dat.vanilla exists: a build once wrote a shader into shadersobj.dat. */
  hasShadersObjBackup?: boolean;
  /** shadersobj.dat differs from its backup, so a shader mod is installed. */
  shadersObjModified?: boolean;
}

export interface ImportLegacyResult extends Envelope {
  imported: number;
  fragmentsImported: number;
}

export interface BuildResult extends Envelope {
  overriddenEntries: number;
  addedEntries: number;
  pluginsDeployed: number;
  pluginsRemoved: number;
  /** Plugin files whose bin\plugins target exists but isn't JackAll's - left untouched. */
  pluginCollisions: string[];
  /** Shader files go into shadersobj.dat, never patch.dat: how many were written, or whether the
   * stock archive was copied back because no mod has a shader any more. */
  shadersObj: { replaced: number; restored: boolean };
  /** Places where the build kept one mod's version over another's. A headless build has nobody to ask. */
  conflicts: Array<{
    /** See ConflictKind in JackAll.Core. */
    kind: 'fragment' | 'file' | 'overlaid';
    /** The container the fragment id is relative to, or for a `file` conflict the file itself. */
    container: string;
    /** Empty for a `file` conflict. */
    fragmentId: string;
    /** Both mods added this fragment as new content rather than editing an existing one. */
    isNewEntry: boolean;
    winningLayer: string;
    overruledLayers: string[];
    /** The conflict and what to do about it, as one sentence. */
    message: string;
  }>;
  /** Two mods' sound banks holding different records under the same ids, installed anyway. jackall-cli
   * stops on these instead, so its result never has the field. */
  soundIdClashes?: Array<{
    /** The clash and what to do about it, as one sentence. */
    message: string;
  }>;
}

export class JackAllError extends Error {
  constructor(message: string) {
    super(message);
    this.name = 'JackAllError';
  }
}

/** JACKALL_MI points at a local `dotnet build` output instead of the bundled exe. */
function cliPath(): string {
  return process.env.JACKALL_MI ?? path.join(__dirname, 'bin', 'jackall-mi.exe');
}

export interface RunOptions {
  /** Called for each stderr line - the CLI's progress channel. */
  onProgress?: (line: string) => void;
}

async function run<T extends Envelope>(args: string[], options: RunOptions = {}): Promise<T> {
  return new Promise<T>((resolve, reject) => {
    const child = spawn(cliPath(), [...args, '--json'], { windowsHide: true });

    let out = '';
    let tail = '';
    let last = '';

    child.stdout.setEncoding('utf8');
    child.stdout.on('data', (chunk: string) => { out += chunk; });

    child.stderr.setEncoding('utf8');
    child.stderr.on('data', (chunk: string) => {
      // Progress arrives as whole lines; hold back the partial one at the end until it completes.
      tail += chunk;
      const lines = tail.split(/\r?\n/);
      tail = lines.pop() ?? '';
      for (const line of lines) {
        if (line.length > 0) {
          last = line;
          options.onProgress?.(line);
        }
      }
    });

    child.on('error', err => reject(
      new JackAllError(`Couldn't run jackall-mi (${cliPath()}): ${err.message}`)));

    child.on('close', () => {
      let parsed: T;
      try {
        parsed = JSON.parse(out.trim()) as T;
      } catch {
        // No document means the CLI died before writing one - a crash, a missing dependency, a
        // truncated pipe. Whatever it last managed to say is the only evidence there is.
        reject(new JackAllError(
          `jackall-mi produced no result. ${tail.trim() || last || 'No output.'}`));
        return;
      }
      if (!parsed.ok) {
        reject(new JackAllError(parsed.error ?? 'jackall-mi reported an unspecified failure.'));
        return;
      }
      resolve(parsed);
    });
  });
}

export function status(gamePath: string): Promise<StatusResult> {
  return run<StatusResult>(['mod', 'status', '--game', gamePath]);
}

export function importLegacy(
  gamePath: string, from: string, outDir: string, name: string, options?: RunOptions,
): Promise<ImportLegacyResult> {
  return run<ImportLegacyResult>(
    ['mod', 'import-legacy', '--game', gamePath, '--from', from, '--out', outDir, '--name', name],
    options);
}

/**
 * Rebuilds patch.dat/patch.fat (and shadersobj.dat, when a layer holds a shader) from the vanilla
 * backups plus layerDirs, in the order given - later layers win. Passing no layers is meaningful: it
 * restores both to stock.
 */
export function build(
  gamePath: string, layerDirs: string[], options?: RunOptions & { force?: boolean },
): Promise<BuildResult> {
  const args = ['mod', 'build', '--game', gamePath];
  layerDirs.forEach(dir => args.push('--layer', dir));
  if (options?.force) {
    args.push('--force');
  }
  return run<BuildResult>(args, options);
}

export interface RestoreResult extends Envelope {
  shadersObjRestored: boolean;
}

export function restore(gamePath: string, options?: RunOptions): Promise<RestoreResult> {
  return run<RestoreResult>(['mod', 'restore', '--game', gamePath], options);
}
