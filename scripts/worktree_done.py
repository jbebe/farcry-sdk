"""Puts a finished worktree's work on main as one commit, then removes the worktree.

    python scripts/worktree_done.py <name> "<Project>: <what changed>"
    python scripts/worktree_done.py <name> "<Project>: <what changed>" --resolved

Run from the main tree, after ExitWorktree. The paths go from git to git, NUL-separated, and the
commit takes only them, so whatever else sits in the shared index stays out. A refused merge or a
failed commit leaves the main tree as it was and exits 1. A conflict exits 2 and stays in the main
tree: resolve it there, then run again with --resolved, which commits without merging again.
"""

import argparse
import subprocess
import sys
from pathlib import Path


def git(*args, cwd, input=None, check=True):
    result = subprocess.run(["git", "--literal-pathspecs", *args], cwd=cwd, input=input,
                            capture_output=True)
    if check and result.returncode != 0:
        sys.exit(f"git {' '.join(args)} failed:\n{result.stderr.decode(errors='replace')}")
    return result


def nul_list(output):
    return [path for path in output.split(b"\0") if path]


def restore(main, paths):
    # Back to HEAD: a path the squash added goes, one it deleted or changed comes back.
    git("restore", "--staged", "--worktree", "--source=HEAD", "--pathspec-from-file=-",
        "--pathspec-file-nul", cwd=main, input=b"\0".join(paths), check=False)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("name")
    parser.add_argument("subject")
    parser.add_argument("--resolved", action="store_true")
    args = parser.parse_args()

    common = git("rev-parse", "--path-format=absolute", "--git-common-dir", cwd=Path.cwd())
    main_tree = Path(common.stdout.decode().strip()).parent
    here = Path(git("rev-parse", "--show-toplevel", cwd=Path.cwd()).stdout.decode().strip())
    if here.resolve() != main_tree.resolve():
        sys.exit(f"run from the main tree, {main_tree}, after ExitWorktree")
    tree = main_tree / ".claude" / "worktrees" / args.name
    if not tree.is_dir():
        sys.exit(f"no worktree at {tree}")
    if git("status", "--porcelain", cwd=tree).stdout:
        sys.exit(f"{tree} has uncommitted changes: commit them there first")

    head = git("rev-parse", "HEAD", cwd=tree).stdout.decode().strip()
    paths = nul_list(git("diff", "-z", "--no-renames", "--name-only", f"main...{head}",
                         cwd=main_tree).stdout)
    if not paths:
        sys.exit(f"{tree} changes nothing against main")

    if not args.resolved:
        merge = git("merge", "--squash", head, cwd=main_tree, check=False)
        if merge.returncode != 0:
            conflicts = nul_list(git("diff", "-z", "--name-only", "--diff-filter=U",
                                     cwd=main_tree).stdout)
            if conflicts:
                print("conflicts, left in the main tree to resolve:", file=sys.stderr)
                for path in conflicts:
                    print(f"  {path.decode(errors='replace')}", file=sys.stderr)
                print("then run again with --resolved", file=sys.stderr)
                sys.exit(2)
            sys.exit(f"merge refused, main tree left as it was:\n"
                     f"{(merge.stdout + merge.stderr).decode(errors='replace')}")

    commit = git("commit", "-q", "-m", args.subject, "--pathspec-from-file=-",
                 "--pathspec-file-nul", cwd=main_tree, input=b"\0".join(paths), check=False)
    if commit.returncode != 0:
        restore(main_tree, paths)
        sys.exit(f"commit failed, its paths left as they were:\n"
                 f"{(commit.stdout + commit.stderr).decode(errors='replace')}")
    print(git("log", "--oneline", "-1", cwd=main_tree).stdout.decode().strip())
    print(f"{len(paths)} paths committed")

    removed = git("worktree", "remove", str(tree), cwd=main_tree, check=False)
    if removed.returncode != 0:
        print(f"worktree kept, remove it by hand:\n{removed.stderr.decode(errors='replace')}",
              file=sys.stderr)


if __name__ == "__main__":
    main()
