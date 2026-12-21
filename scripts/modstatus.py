"""The state of every mod, for /status, /release-check and the affected-mods check.

What is decided by hand comes from each project's STATUS.md; everything else - tags, commits since
them, open issues, staleness, dependencies - is computed here on every call, so it cannot go stale.
The STATUS.md format is documented in .claude/skills/status/SKILL.md.
"""
import concurrent.futures
import datetime as dt
import fnmatch
import functools
import json
import re
import subprocess
import sys
from dataclasses import dataclass, field
from pathlib import Path

import nexus_page

REPO = Path(__file__).resolve().parent.parent

STATES = ("in progress", "new", "done", "on hold", "postponed", "scrapped")
OPEN_STATES = ("in progress", "new")
RECORDS = ("played", "page text", "simplify", "reach")
# The reach check covers only work after /reach existed: a mod with nothing newer passes.
REACH_SINCE = "82aa8fbb"
PAGE_TEXT = (nexus_page.SUMMARY, nexus_page.DESCRIPTION)
# What a release requires on Nexus besides FCSE (RELEASING.md), the one other file a mod's assets/ holds.
NEXUS_REQUIRES = "assets/nexus-requires.txt"
IMAGE_SUFFIXES = (".png", ".jpg", ".jpeg", ".gif", ".webp")

# Inside a project, what is neither code nor data: changing it leaves a "played" approval current and
# needs no changelog line.
NOT_CODE = ("*.md", "assets", ".gitignore")
# Code inside a project that its own build does not compile, so it is no part of the project's change.
NOT_BUILT = {"tools/FCSE": ("include/dunia",)}

# What a mod runs on without building against it: FCSE's loader for a plugin, and JackAll's and
# Vortex's install path for a layer. A change here can change a mod's behaviour with no rebuild.
PLUGIN_RUNTIME = ("tools/FCSE/src/**",)
LAYER_RUNTIME = (
    "tools/JackAll/src/JackAll.Core/Mods/**",
    "tools/JackAll/src/JackAll.Core/Format/*Merge*.cs",
    "tools/JackAll/src/JackAll.Core/Format/**/*Merge*.cs",
    "tools/JackAll/src/JackAll.ModInstaller/**",
    "tools/JackAll/src/JackAll.Cli/Commands/Mod/**",
    "tools/vortex-farcry2/src/**",
)
# Shared by every release rather than built into any mod.
RELEASE_TOOLING = (".github/**", "scripts/changelog.ps1", "scripts/nexus-page.ps1", "scripts/nexus_requires.py")

BUILD_FILES = ("CMakeLists.txt", "*.cmake", "*.ps1", "*.py", "CMakePresets.json", "package.json",
               "webpack.config.js", "src/*/*.csproj")
OUTPUT_DIRS = {"bin", "obj", "out", "node_modules", "dist", "__pycache__"}


def under(path, prefix):
    return path == prefix or path.startswith(prefix.rstrip("/") + "/")


def is_code(inside, directory=""):
    """Whether a path inside a project (relative to it) is code or data its build compiles."""
    return not any(fnmatch.fnmatch(inside, p) or under(inside, p)
                   for p in NOT_CODE + NOT_BUILT.get(directory, ()))


def container(inside):
    """The merged container a layer file belongs to - a folder named like a file, or a .fragment.xml -
    or None for a whole file that replaces the game's."""
    parts = inside.split("/")
    for part in parts[1:-1]:
        if "." in part:
            return part
    return parts[-1].removesuffix(".fragment.xml") if inside.endswith(".fragment.xml") else None


def git(*args, check=True):
    result = subprocess.run(["git", "-C", str(REPO), *args], capture_output=True, text=True,
                            encoding="utf-8", errors="replace")
    if check and result.returncode != 0:
        raise RuntimeError(f"git {' '.join(args)}: {result.stderr.strip()}")
    return result.stdout


# The main working tree, which holds what git ignores (tmp\, tests' approved pictures) also when this
# runs from a worktree.
MAIN_TREE = Path(git("rev-parse", "--path-format=absolute", "--git-common-dir", check=False).strip()
                 or REPO / ".git").parent


def git_ok(*args):
    return subprocess.run(["git", "-C", str(REPO), *args], capture_output=True).returncode == 0


def parallel(fn, items):
    with concurrent.futures.ThreadPoolExecutor(max_workers=12) as pool:
        return list(pool.map(fn, items))


def matches(path, patterns):
    return any(fnmatch.fnmatch(path, p) or path == p.rstrip("/*") for p in patterns)


@dataclass
class Record:
    kind: str
    sha: str
    date: str
    note: str


@dataclass
class Feature:
    state: str
    text: str


@dataclass
class Status:
    name: str = ""
    purpose: str = ""
    stage: str = ""
    features: list = field(default_factory=list)
    records: dict = field(default_factory=dict)
    waits: list = field(default_factory=list)
    collisions: dict = field(default_factory=dict)
    # What the user has still to try in game themselves, one line each.
    validate: list = field(default_factory=list)
    errors: list = field(default_factory=list)


FEATURE = re.compile(r"^- \[([a-z ]+)\]\s+(.+)$")
RECORD = re.compile(r"^- ([a-z ]+):\s+([0-9a-f]{7,40})\s+(\d{4}-\d{2}-\d{2})(?:\s+-\s+(.*))?$")
TAG = re.compile(r"^[A-Za-z0-9][\w.-]*-\d+\.\d+\.\d+(?:-[\w.]+)?$")


def parse_status(text):
    status = Status()
    section = ""
    for number, raw in enumerate(text.splitlines(), 1):
        line = raw.strip()
        if line.startswith("# "):
            status.name = line[2:].strip()
        elif line.startswith("## "):
            section = line[3:].strip().lower()
        elif line.startswith("Purpose:") and not section:
            status.purpose = line[8:].strip()
        elif line.startswith("Stage:") and not section:
            status.stage = line[6:].strip()
        elif not line.startswith("- "):
            continue
        elif section == "features":
            m = FEATURE.match(line)
            if m and m.group(1) in STATES:
                status.features.append(Feature(m.group(1), m.group(2)))
            else:
                status.errors.append(f"line {number}: not '- [<state>] <feature>' with a known state")
        elif section in ("approvals", "checks"):
            m = RECORD.match(line)
            if not m or m.group(1) not in RECORDS:
                status.errors.append(f"line {number}: not '- <kind>: <sha> <YYYY-MM-DD> - <note>'")
                continue
            record = Record(m.group(1), m.group(2), m.group(3), m.group(4) or "")
            current = status.records.get(record.kind)
            if current is None or record.date >= current.date:
                status.records[record.kind] = record
        elif section == "to validate":
            status.validate.append(line[2:].strip())
        elif section == "release order":
            body = line[2:].strip()
            after = re.match(r"after\s+(\S+)$", body)
            status.waits.append((after.group(1), body) if after and TAG.match(after.group(1))
                                else (None, body))
        elif section == "collisions":
            m = re.match(r"^- ([\w.-]+):\s+(.+)$", line)
            if m:
                status.collisions[m.group(1).lower()] = m.group(2)
            else:
                status.errors.append(f"line {number}: not '- <mod folder>: <decision>'")
    return status


@dataclass
class Project:
    dir: str
    status: Status
    is_mod: bool
    tag_prefix: str = ""
    workflow: Path = None

    @property
    def key(self):
        return self.dir.rsplit("/", 1)[-1]

    @property
    def label(self):
        return "mod:" + self.key.lower()

    @property
    def name(self):
        return self.status.name or self.key

    @property
    def path(self):
        return REPO / self.dir

    @property
    def is_plugin(self):
        return "tools/FCSE/include" in build_deps(self)

    @property
    def has_layer(self):
        return (self.path / "layer").is_dir()

    def code_pathspecs(self):
        """The mod's own code and data."""
        return [self.dir] + [f":(exclude){self.dir}/{p}" for p in NOT_CODE + NOT_BUILT.get(self.dir, ())]

    def change_pathspecs(self):
        """What a release of the mod carries: its code and data, and what its build compiles in."""
        return [*self.code_pathspecs(), *compiled_deps(self)]

    def files(self, untracked=True):
        """The project's files relative to it: what git tracks, and with `untracked` what it does not
        ignore either."""
        return _files(self.dir, untracked)

    def changelog(self):
        """The changelog's versions, newest first, and how many lines its Unreleased section holds."""
        path = self.path / "CHANGELOG.md"
        if not path.exists():
            return None, 0
        versions, unreleased, section = [], 0, None
        for line in path.read_text(encoding="utf-8").splitlines():
            m = re.match(r"^## \[([^\]]+)\]", line)
            if m:
                section = m.group(1)
                if section.lower() != "unreleased":
                    versions.append(section)
            elif section and section.lower() == "unreleased" and line.strip().startswith("-"):
                unreleased += 1
        return versions, unreleased


@functools.cache
def _files(directory, untracked):
    extra = ["--others", "--exclude-standard"] if untracked else []
    return tuple(line[len(directory) + 1:] for line in git("ls-files", "--cached", *extra, "--", directory).splitlines())


def release_workflows():
    """{project directory: (tag prefix, workflow path)}, read from the workflows that release them."""
    found = {}
    for workflow in (REPO / ".github" / "workflows").glob("*-release.yml"):
        text = workflow.read_text(encoding="utf-8")
        directory = re.search(r"^\s*directory:\s*(\S+)", text, re.M)
        prefix = re.search(r"^\s*tag_prefix:\s*(\S+)", text, re.M)
        if directory and prefix:
            found[directory.group(1).strip("'\"")] = (prefix.group(1).strip("'\""), workflow)
    return found


def projects():
    workflows = release_workflows()
    found = []
    for root in ("mods", "tools"):
        for path in sorted((REPO / root).glob("*/STATUS.md")):
            directory = path.parent.relative_to(REPO).as_posix()
            prefix, workflow = workflows.get(directory, ("", None))
            found.append(Project(directory, parse_status(path.read_text(encoding="utf-8")), root == "mods",
                                 prefix, workflow))
    return found


def find(name, candidates):
    """The project a user's word names: its folder, title, tag prefix or label, or a unique prefix."""
    word = name.lower().removeprefix("mod:").strip()
    for p in candidates:
        if word in (p.key.lower(), p.name.lower(), p.tag_prefix.lower()):
            return p
    hits = [p for p in candidates
            if p.key.lower().startswith(word) or p.name.lower().startswith(word)]
    return hits[0] if len(hits) == 1 else None


def require(name, candidates):
    """find(), or the known names and exit 2 when the word names no project."""
    project = find(name, candidates)
    if project is None:
        print(f"No mod matches '{name}'. Known: {', '.join(p.key for p in candidates)}")
        sys.exit(2)
    return project


# --- dependencies ---------------------------------------------------------------------------------

def _normalise(path):
    """A repository path cut at its first build-output folder, or at the nearest folder that exists."""
    parts = []
    for part in path.relative_to(REPO).parts:
        if part.lower() in OUTPUT_DIRS:
            break
        parts.append(part)
    candidate = REPO.joinpath(*parts) if parts else REPO
    while candidate != REPO and not candidate.exists():
        candidate = candidate.parent
    return candidate


def _csproj_closure(csproj, seen):
    folder = csproj.parent
    if folder in seen:
        return
    seen.add(folder)
    for ref in re.findall(r'<ProjectReference\s+Include="([^"]+)"', csproj.read_text(encoding="utf-8")):
        target = (folder / ref.replace("\\", "/")).resolve()
        if target.exists():
            _csproj_closure(target, seen)


def _code_only(file):
    """The build file's text without comments, so a path named in prose is not a dependency."""
    text = file.read_text(encoding="utf-8", errors="replace")
    if file.suffix == ".ps1":
        text = re.sub(r"<#.*?#>", "", text, flags=re.S)
    if file.suffix == ".py":
        text = re.sub(r'""".*?"""', "", text, flags=re.S)
    if file.suffix in (".json", ".js"):
        return re.sub(r"(?m)^\s*//.*$", "", text)
    if file.suffix == ".csproj":
        return re.sub(r"<!--.*?-->", "", text, flags=re.S)
    return re.sub(r"(?m)(^|\s)#.*$", r"\1", text)


def build_deps(project):
    """Repository paths outside the project that its build files point at, sorted.

    Read from CMakeLists, build scripts and the like rather than declared anywhere, so a new include
    directory or script is picked up the moment the build uses it.
    """
    return list(_build_deps(project.dir))


@functools.cache
def _build_deps(directory):
    root = REPO / directory
    files = [f for pattern in BUILD_FILES for f in root.glob(pattern)] + list((root / "cmake").glob("*.cmake"))
    found = set()
    for file in files:
        text = _code_only(file)
        refs = [(file.parent / m.rstrip(".")).resolve()
                for m in re.findall(r"(?<![\w.])((?:\.\.[\\/])+[\w.+-]+(?:[\\/][\w.+-]+)*)", text)]
        refs += [REPO / m.rstrip(".").replace("\\", "/")
                 for m in re.findall(r"(?<![\w.])((?:tools|mods|scripts)[\\/][\w.+-]+(?:[\\/][\w.+-]+)*)", text)]
        if file.suffix == ".py":
            refs += [REPO / "scripts" / f"{m}.py"
                     for m in re.findall(r"^\s*(?:from|import)\s+(\w+)", text, re.M)
                     if (REPO / "scripts" / f"{m}.py").exists()]
        for ref in refs:
            try:
                target = _normalise(ref)
            except ValueError:
                continue
            if target.suffix == ".csproj":
                folders = set()
                _csproj_closure(target, folders)
                found.update(folders)
            else:
                found.add(target)
    deps = set()
    for target in found:
        rel = target.relative_to(REPO).as_posix() if target != REPO else ""
        if rel.count("/") >= 1 and not under(rel, directory) and not under(directory, rel):
            deps.add(rel)
    # A path under another dependency adds nothing.
    return tuple(sorted(d for d in deps if not any(under(d, o) for o in deps if o != d)))


def is_tool_dep(path):
    """A tool the build or install runs - a whole project named as one ("build tools\\JackAll"), JackAll's
    CLI, a third-party tool, a check script - rather than code or data built into the mod."""
    return (is_project_root(path) or path.startswith(("tools/JackAll/src/JackAll.Cli", "tools/third-party/"))
            or re.search(r"(^|/)verify_\w+\.(py|ps1)$", path) is not None)


def is_project_root(path):
    return re.fullmatch(r"(?:tools|mods)/[^/]+", path) is not None


def compiled_deps(project):
    return list(_compiled_deps(project.dir))


@functools.cache
def _compiled_deps(directory):
    """The build deps compiled into the project, an include folder narrowed to the code the project
    names (an #include, a CMake include) and the files those name in turn. A folder holding its own
    project file is compiled whole."""
    text = None
    out = []
    for dep in (d for d in _build_deps(directory) if not is_tool_dep(d)):
        candidates = {f for f in _files(dep, False) if is_code(f)} if (REPO / dep).is_dir() else set()
        if not candidates or any(f.endswith(PROJECT_FILES) for f in candidates):
            out.append(dep)
            continue
        if text is None:
            text = "\n".join(_read(REPO / directory / p) for p in _files(directory, True)
                             if p.lower().endswith(NAMING_SUFFIXES))
        named, seen = set(), text
        while True:
            # The shared Dunia headers keep bare names many mods reuse, so only their include path names one.
            more = {f for f in candidates - named
                    if (f if f.startswith("dunia/") else Path(f).name) in seen}
            if not more:
                break
            named |= more
            seen = "\n".join(_read(REPO / dep / f) for f in more)
        out += sorted(f"{dep}/{f}" for f in named) or [dep]
    return tuple(out)


NAMING_SUFFIXES = (".cpp", ".h", ".hpp", ".inl", ".fx", ".hlsl", ".txt", ".cmake", ".ps1", ".py", ".json")
PROJECT_FILES = (".csproj", "CMakeLists.txt", "package.json")


def _read(path):
    try:
        return path.read_text(encoding="utf-8", errors="replace")
    except OSError:
        return ""


def runtime_patterns(project):
    patterns = []
    if project.is_plugin:
        patterns += PLUGIN_RUNTIME
    if project.has_layer:
        patterns += LAYER_RUNTIME
    return patterns


# --- git state ------------------------------------------------------------------------------------

def local_tags():
    tags = {}
    for line in git("for-each-ref", "refs/tags", "--format=%(refname:short) %(*objectname) %(objectname)").splitlines():
        parts = line.split()
        if parts:
            tags[parts[0]] = parts[1] if len(parts) == 3 else parts[-1]
    return tags


def version_key(version):
    base, _, pre = version.partition("-")
    numbers = tuple(int(n) if n.isdigit() else 0 for n in base.split("."))
    return numbers, pre == "", pre


def tag_versions(tag_prefix, tags):
    """The versions tagged under a prefix, oldest first."""
    prefix = tag_prefix + "-"
    return sorted((t[len(prefix):] for t in tags if t.startswith(prefix) and re.match(r"\d", t[len(prefix):])),
                  key=version_key)


def last_tag(project, tags):
    versions = tag_versions(project.tag_prefix, tags) if project.tag_prefix else []
    if not versions:
        return None
    return f"{project.tag_prefix}-{versions[-1]}", versions[-1]


@functools.cache
def has_commit(sha):
    return git_ok("cat-file", "-e", f"{sha}^{{commit}}")


@functools.cache
def is_ancestor(older, newer):
    return git_ok("merge-base", "--is-ancestor", older, newer)


def commits(since, pathspecs):
    """(sha, subject) of each commit after `since` (or ever, if None) touching the paths."""
    rng = [f"{since}..HEAD"] if since else ["HEAD"]
    out = git("log", "--format=%h%x09%s", *rng, "--", *pathspecs, check=False)
    return [tuple(line.split("\t", 1)) for line in out.splitlines() if "\t" in line]


@functools.cache
def dirty_paths():
    """Paths with uncommitted changes, tracked or new."""
    return tuple(line[3:].split(" -> ")[-1].strip('"') for line in git("status", "--porcelain", "-uall").splitlines())


def dirty_under(pathspecs):
    """The uncommitted paths the pathspecs cover, read off one cached `git status`."""
    includes = [p for p in pathspecs if not p.startswith(":(exclude)")]
    excludes = [p[len(":(exclude)"):] for p in pathspecs if p.startswith(":(exclude)")]
    return [path for path in dirty_paths()
            if any(under(path, i) for i in includes)
            and not any(fnmatch.fnmatch(path, e) or under(path, e) for e in excludes)]


# --- GitHub ---------------------------------------------------------------------------------------

def _repo_slug():
    url = git("remote", "get-url", "origin").strip()
    m = re.search(r"github\.com[:/]([^/]+)/(.+?)(?:\.git)?$", url)
    return (m.group(1), m.group(2)) if m else (None, None)


@dataclass
class Issue:
    number: int
    title: str
    labels: list

    @property
    def priority(self):
        return next((l for l in self.labels if re.fullmatch(r"p[1-3]", l)), "")


def github():
    """Open issues and the remote's tags in one call, or (None, {}) when GitHub cannot be reached."""
    owner, name = _repo_slug()
    if not owner:
        return None, {}
    query = """query($owner:String!, $name:String!) { repository(owner:$owner, name:$name) {
      issues(states:OPEN, first:100) { nodes { number title labels(first:30) { nodes { name } } } }
      refs(refPrefix:"refs/tags/", first:100, orderBy:{field:TAG_COMMIT_DATE, direction:DESC}) {
        nodes { name target { oid ... on Tag { target { oid } } } } } } }"""
    try:
        result = subprocess.run(["gh", "api", "graphql", "-f", f"query={query}", "-F", f"owner={owner}",
                                 "-F", f"name={name}"], capture_output=True, text=True, encoding="utf-8",
                                timeout=20)
    except (OSError, subprocess.TimeoutExpired):
        return None, {}
    if result.returncode != 0:
        return None, {}
    repo = json.loads(result.stdout)["data"]["repository"]
    issues = [Issue(n["number"], n["title"], [l["name"] for l in n["labels"]["nodes"]])
              for n in repo["issues"]["nodes"]]
    tags = {}
    for n in repo["refs"]["nodes"]:
        target = n["target"]
        tags[n["name"]] = (target.get("target") or {}).get("oid") or target["oid"]
    return issues, tags


# --- Nexus ----------------------------------------------------------------------------------------

def nexus_last_capture():
    """When Nexus pages were last captured: the newest of seen.json and Downloads/nexus-*.json."""
    stamps = []
    seen = REPO / "tools" / "nexus-inbox" / "seen.json"
    if seen.exists():
        stamps.append(seen.stat().st_mtime)
    downloads = Path.home() / "Downloads"
    if downloads.is_dir():
        stamps += [f.stat().st_mtime for f in downloads.glob("nexus-*.json")]
    return dt.datetime.fromtimestamp(max(stamps)) if stamps else None


def nexus_due(now):
    """(due, last capture): due on a Saturday or Sunday when the last capture is over 7 days old."""
    last = nexus_last_capture()
    stale = last is None or (now - last).days > 7
    return now.weekday() >= 5 and stale, last


# --- checks ---------------------------------------------------------------------------------------

@dataclass
class Check:
    name: str
    state: str
    detail: str = ""
    fix: str = ""


SIMPLIFY_FIX = "run /simplify over everything since the last tag, then record it"


def feature_check(project):
    open_ = [f for f in project.status.features if f.state in OPEN_STATES]
    if not open_:
        return Check("features", "pass", f"{len(project.status.features)} listed, none new or in progress")
    counts = {s: sum(f.state == s for f in open_) for s in OPEN_STATES}
    detail = ", ".join(f"{n} {s}" for s, n in counts.items() if n)
    return Check("features", "fail", detail,
                 "finish them, or mark each on hold, postponed or scrapped in STATUS.md")


def record_check(project, kind, pathspecs, fix):
    """A recorded approval or check: missing, stale once its paths changed after it, or current."""
    record = project.status.records.get(kind)
    if record is None:
        return Check(kind, "fail", "not recorded", fix)
    if not has_commit(record.sha):
        return Check(kind, "fail", f"commit {record.sha} not found", fix)
    changed = commits(record.sha, pathspecs)
    reasons = [f"{len(changed)} commit{'s' if len(changed) != 1 else ''} since"] if changed else []
    if dirty_under(pathspecs):
        reasons.append("uncommitted edits")
    if reasons:
        return Check(kind, "stale", ", ".join(reasons), fix)
    return Check(kind, "pass", f"{record.sha} {record.date}" + (f" - {record.note}" if record.note else ""))


def simplify_check(project, tag):
    check = record_check(project, "simplify", project.code_pathspecs(), SIMPLIFY_FIX)
    record = project.status.records.get("simplify")
    if check.state == "pass" and tag and tag[2] and not is_ancestor(tag[2], record.sha):
        return Check("simplify", "stale", f"{record.sha} ran before {tag[0]}", SIMPLIFY_FIX)
    return check


def reach_check(project, tag):
    """/reach recorded after the last code change, over a range that starts no later than the release's:
    the last tag, or REACH_SINCE where that is newer."""
    if not project.is_mod:
        return Check("reach", "pass", "a tool, not a mod: /reach is for mods/")
    since, label = REACH_SINCE, REACH_SINCE
    if tag and tag[2] and is_ancestor(REACH_SINCE, tag[2]):
        since, label = tag[2], tag[0]
    fix = f"run /reach {project.dir} since {label}, then record it"
    pathspecs = project.code_pathspecs()
    if not commits(since, pathspecs) and not dirty_under(pathspecs):
        return Check("reach", "pass", f"nothing new since {label}")
    check = record_check(project, "reach", pathspecs, fix)
    if check.state != "pass":
        return check
    record = project.status.records["reach"]
    start = re.match(r"since (\S+)", record.note)
    if not start or not has_commit(start.group(1)) or not is_ancestor(start.group(1), since):
        return Check("reach", "stale", f"{record.sha} covers {record.note or 'no range'}, not since {label}", fix)
    return check


def assets_check(project):
    # A mod keeps its pictures in assets/images/ (the skeleton); a tool's assets/ is laid out its own way.
    folder = project.path / "assets" / ("images" if project.is_mod else "")
    missing = [p.split("/")[-1] for p in PAGE_TEXT if not (project.path / p).exists()]
    images = [f for f in folder.rglob("*") if f.suffix.lower() in IMAGE_SUFFIXES] if folder.is_dir() else []
    problems = missing + ([] if images else [f"no images in {folder.relative_to(project.path).as_posix()}/"])
    if nexus_page.problems(project.path):
        problems.append("page text breaks the rules")
    if problems:
        return Check("assets", "fail", ", ".join(problems),
                     f"add what is missing to assets/; python scripts/nexus_page.py {project.dir} lists the rules broken")
    return Check("assets", "pass", f"page text and {len(images)} images")


def skeleton_check(project):
    """The mod against docs/docs/modding/mod-skeleton.md, on what git tracks; the page text and pictures
    are the assets row's."""
    if not project.is_mod:
        return Check("skeleton", "pass", "a tool, not a mod: the skeleton is for mods/")
    tracked = set(project.files(untracked=False))
    required = ["README.md", "README-release.md", "CHANGELOG.md", "STATUS.md", ".gitignore"]
    plugin = project.is_plugin
    if plugin:
        required += ["CMakeLists.txt", "CMakePresets.json", "build.ps1", "src/main.cpp"]
    problems = [f"no {p}" for p in required if p not in tracked]
    strays = sorted(p for p in tracked if p.startswith("assets/") and p not in PAGE_TEXT
                    and p != NEXUS_REQUIRES and not p.startswith("assets/images/"))
    if strays:
        problems.append(f"{len(strays)} other file{'s' if len(strays) > 1 else ''} in assets/ ({strays[0]})")
    has_layer = any(p.startswith("layer/") for p in tracked)
    if not plugin and not has_layer:
        problems.append("no layer/")
    if plugin and has_layer:
        ignore = (project.path / ".gitignore").read_text(encoding="utf-8") if ".gitignore" in tracked else ""
        if not re.search(r"^/?layer/plugins/\S+\.dll\s*$", ignore, re.M):
            problems.append("the built DLL under layer/plugins/ is not gitignored")
    if not project.workflow:
        problems.append("no release workflow")
    if f"`{project.dir}`" not in (REPO / "RELEASING.md").read_text(encoding="utf-8"):
        problems.append("no row in RELEASING.md")
    if problems:
        return Check("skeleton", "fail", "; ".join(problems), "lay it out as docs/docs/modding/mod-skeleton.md says")
    return Check("skeleton", "pass", "matches docs/docs/modding/mod-skeleton.md")


def notes_check(state):
    if state.versions is None:
        return Check("changelog", "fail", "no CHANGELOG.md", "add one with an [Unreleased] section")
    if state.prepared:
        return Check("changelog", "pass", f"{state.prepared} prepared")
    if state.code_unreleased and not state.notes:
        return Check("changelog", "fail", "code or data changed since the tag, no notes under [Unreleased]",
                     "add a line under [Unreleased] for each change a player would notice")
    return Check("changelog", "pass", f"{state.notes} unreleased notes")


def quick_checks(state):
    """The release-bar rows cheap enough for the session-start board."""
    project = state.project
    return [feature_check(project),
            record_check(project, "played", project.code_pathspecs(),
                         "play it, and record the user's approval in STATUS.md"),
            simplify_check(project, state.tag),
            reach_check(project, state.tag),
            notes_check(state),
            assets_check(project),
            record_check(project, "page text", [f"{project.dir}/{p}" for p in PAGE_TEXT],
                         "have the user read nexus-description.bbcode and nexus-summary.txt, then record it"),
            skeleton_check(project)]


# --- the whole picture ----------------------------------------------------------------------------

@dataclass
class State:
    project: Project
    tag: tuple = None
    versions: list = None
    notes: int = 0
    prepared: str = ""
    unreleased: list = field(default_factory=list)
    code_unreleased: bool = False
    issues: list = field(default_factory=list)
    checks: list = field(default_factory=list)
    waits: list = field(default_factory=list)


def _state(project, tags):
    state = State(project)
    found = last_tag(project, tags)
    if found:
        sha = tags[found[0]]
        state.tag = (found[0], found[1], sha if has_commit(sha) else "")
    state.versions, state.notes = project.changelog()
    if state.versions and (not found or version_key(state.versions[0]) > version_key(found[1])):
        state.prepared = state.versions[0]
    since = state.tag[2] if state.tag else None
    # A tag whose commit this clone lacks says nothing about what came after it.
    if not state.tag or since:
        rng = [f"{since}..HEAD"] if since else ["HEAD"]
        deps = compiled_deps(project)
        out = git("log", "--format=%x00%h%x09%s", "--name-only", *rng, "--", project.dir,
                  f":(exclude){project.dir}/STATUS.md",
                  *(f":(exclude){project.dir}/{p}" for p in NOT_BUILT.get(project.dir, ())), *deps, check=False)
        for entry in out.split("\0")[1:]:
            head, *paths = entry.strip().splitlines()
            sha, _, subject = head.partition("\t")
            state.unreleased.append((sha, subject))
            state.code_unreleased |= any(any(under(f, d) for d in deps) or
                                         (under(f, project.dir) and is_code(f[len(project.dir) + 1:], project.dir))
                                         for f in paths if f)
    state.checks = quick_checks(state)
    return state


def gather(all_projects, selected=None, online=True):
    """(each chosen project's computed state, the open issues - None when offline)."""
    with concurrent.futures.ThreadPoolExecutor(max_workers=1) as pool:
        remote = pool.submit(github) if online else None
        tags = local_tags()
        states = parallel(lambda p: _state(p, tags), selected or all_projects)
        issues, remote_tags = remote.result() if remote else (None, {})
    merged = {**remote_tags, **tags}
    for i, state in enumerate(states):
        # A release tagged by CI and not fetched yet moves the project's last tag.
        if last_tag(state.project, merged) != last_tag(state.project, tags):
            states[i] = state = _state(state.project, merged)
        state.issues = [issue for issue in issues or [] if state.project.label in issue.labels]
        state.waits = [(tag, text, tag is None or tag in merged) for tag, text in state.project.status.waits]
    return states, issues
