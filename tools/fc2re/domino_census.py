# What each Domino system node can do, read from the extracted scripts: its pins, the engine Lua
# bindings it calls, the engine events it waits on, the component events it sends, and the
# single-player graphs that use it; the world objects each graph names; and how the brains answer
# the commands nodes send. No Ghidra needed; bindings.tsv comes from DumpLuaBindings.java, the brains
# from jackall-cli ai unpack.
#
#   python domino_census.py <tmp/gamefiles> <bindings.tsv> <decoded brains dir> <out dir>
#
# Output: nodes.tsv (one row per node), graph_entities.tsv (per entity id a graph names),
# brain_events.tsv (per brain task sending a Domino event), brain_commands.tsv (per command a brain
# answers), and a coverage report on stdout.

import csv
import os
import re
import sys
from collections import Counter, defaultdict

DOMINO_ROOTS = ("common/domino", "worlds/worlds/domino", "downloadcontent/dlc1/dominos/domino")
# Graphs that are not played: tester skips, sandboxes and trade-show demos.
NOT_PLAYED = ("debugboxes/", "gyms/", "demo/")
NOT_PLAYED_PREFIX = "ubidays."
# Global accessors that return a manager whose methods a node then calls.
MANAGER_ACCESSORS = {
    "GetFCXMissionManager": "CFCXMissionManager",
    "GetBuddiesManager": "CBuddiesManager",
    "GetGameplayManager": "CFCXGameplayManager",
    "GetFCXBarkManagerService": "CFCXBarkManagerService",
    "GetWeaponBazaar": "CWeaponBazaar",
}
# Each key is a regex for a call that registers a wait.
WAIT_METHODS = {
    "RegisterOnSpawnCallback": "spawn",
    "RegisterOnRemoveCallback": "remove",
    "RegisterMessageListener": "message",
    "CreateDelay": "timer",
    "CreateListener": "sequence timer",
    "RegisterMissionBankLoadedCallback": "bark bank loaded",
    "RegisterConsoleCommand": "console command",
    "EnableTutorial": "tutorial completed",
    r"Create\w*MessageBox\w*": "message box answered",
}
SEND_METHODS = ("SendRegisteredEventToEntity", "SendCommandEventToEntity", "SendCommandEventToEntity2",
                "QueueCommandEventToEntity", "QueueCommandEventToEntity2")

PIN = re.compile(r'<(ControlIn|ControlOut|DataIn|DataOut)\s+Name="(\w+)"([^>]*)/>')
DISPLAY = re.compile(r'<Display\s+Category="([^"]*)"\s+Text="([^"]*)"')
BOX = re.compile(r'RegisterBox\(\s*"Domino/System/(\w+)\.lua"', re.I)
CALL = re.compile(r'(?<![\w.:])([A-Za-z_]\w*)\s*\(')
METHOD = re.compile(r':\s*([A-Za-z_]\w*)\s*\(')
ACCESSOR = re.compile(r'\b(\w+)_GetInstance\s*\(')
EVENT = re.compile(r'RegisterEventCallback\s*\(([^()]*)\)')
SEND = re.compile(r'(%s)\s*\(\s*[^,()]+,\s*"([^"]+)"' % "|".join(SEND_METHODS))
STRING = re.compile(r'"([^"]*)"')
CREATE = re.compile(r'self\[(\d+)\]\s*=\s*cbox:CreateBox\(\s*"Domino/(System|User)/([\w.]+)\.lua"', re.I)
ID = r'"(\d{16,20})"'
BOX_ID = re.compile(r'self\[(\d+)\]\.(\w+)\s*=\s*' + ID)
VAR_ID = re.compile(r'self\.(\w+)\s*=\s*' + ID)
BOX_VAR = re.compile(r'self\[(\d+)\]\.(\w+)\s*=\s*self\.(\w+)\b')
PATH_ID = re.compile(r'Boxes\[PathID\(\s*"Domino/(System|User)/([\w.]+)\.lua"\s*\)\]\.(\w+)\s*=\s*' + ID, re.I)
ANY_ID = re.compile(ID)
ELEMENT = re.compile(r'<(Plan|Task|Scanner) Name="([^"]+)" Class="([^"]+)"[^>]*?(?:/>|>(.*?)</\1>)', re.S)
TARGET = re.compile(r'<(?:Connection Target|Add Task)="([^"]+)"')


def parse_header(text):
    """The reflection header: category, display text and pins; Delayed outputs listed apart."""
    head = {"category": "", "text": "", "ControlIn": [], "ControlOut": [], "DataIn": [], "DataOut": [],
            "delayed": []}
    m = DISPLAY.search(text)
    if m:
        head["category"], head["text"] = m.group(1), m.group(2)
    for kind, name, rest in PIN.findall(text):
        head[kind].append(name)
        if 'Delayed="true"' in rest:
            head["delayed"].append(name)
    return head


def strip_comments(text):
    """Lua source without -- comments, strings kept."""
    out = []
    for line in text.splitlines():
        if "--" not in line:
            out.append(line)
            continue
        cut, quoted = len(line), False
        for i, ch in enumerate(line):
            if ch == '"':
                quoted = not quoted
            elif not quoted and line.startswith("--", i):
                cut = i
                break
        out.append(line[:cut])
    return "\n".join(out)


def parse_code(text, globals_, methods):
    """Bindings a node calls, the waits it registers and the component events it sends.
    `methods` maps a method name to the classes registering it."""
    code = strip_comments(text)
    calls = set(CALL.findall(code))
    used = {c for c in calls if c in globals_}
    classes = set(ACCESSOR.findall(code)) | {MANAGER_ACCESSORS[g] for g in used if g in MANAGER_ACCESSORS}
    called = set()
    for name in set(METHOD.findall(code)):
        owners = methods.get(name, [])
        narrowed = [o for o in owners if o in classes] or owners
        called |= {"%s:%s" % (o, name) for o in narrowed}
    waits = []
    for args in EVENT.findall(code):
        names = STRING.findall(args)
        waits.append("event:" + (names[-1] if len(names) >= 2 else "?"))
    for method, kind in WAIT_METHODS.items():
        if re.search(r'\b%s\s*\(' % method, code):
            waits.append(kind)
    for m in re.finditer(r'\b(Add\w+EventListener)\s*\(', code):
        waits.append("listener:" + m.group(1))
    sends = sorted({s for _, s in SEND.findall(code)})
    return {"globals": sorted(used), "methods": sorted(called), "waits": sorted(set(waits)), "sends": sends}


def graph_boxes(text):
    """The system node names (lower case) a user graph registers."""
    return {b.lower() for b in BOX.findall(text)}


def node_name(kind, name):
    """A box's node: the system node's name, or "user:<graph>" for a sub-graph."""
    return name.lower() if kind.lower() == "system" else "user:" + name.lower()


def graph_entities(text):
    """(id, graph variable or "", ["node.pin" it feeds]) for each entity id a user graph names."""
    code = strip_comments(text)
    boxes = {n: node_name(kind, name) for n, kind, name in CREATE.findall(code)}
    box = lambda n: boxes.get(n, "box%s" % n)
    feeds = defaultdict(set)
    for n, pin, var in BOX_VAR.findall(code):
        feeds[var].add("%s.%s" % (box(n), pin))
    found = [(eid, "", ["%s.%s" % (box(n), pin)]) for n, pin, eid in BOX_ID.findall(code)]
    found += [(eid, "", ["%s.%s" % (node_name(kind, name), pin)]) for kind, name, pin, eid in PATH_ID.findall(code)]
    found += [(eid, var, sorted(feeds[var])) for var, eid in VAR_ID.findall(code)]
    seen = {eid for eid, _, _ in found}
    return found + [(eid, "?", []) for eid in sorted(set(ANY_ID.findall(code)) - seen)]


def events_of(waits):
    """The engine events in a nodes.tsv waits column."""
    return {w[len("event:"):] for w in waits.split(", ") if w.startswith("event:")}


def brain_elements(text):
    """name -> (class, targets, domino event) per plan, task and scanner; dispatchers -> {command: targets}."""
    elements, dispatch = {}, {}
    for _, name, cls, body in ELEMENT.findall(text):
        body = body or ""
        event = re.search(r'<Parameter Name="DominoEvent" Value="([^"]*)"', body)
        elements[name] = (cls, TARGET.findall(body), event.group(1) if event else None)
        if cls == "CTaskCheckDominoData":
            dispatch[name] = {cmd: TARGET.findall(inner)
                              for cmd, inner in re.findall(r'<Event Name="([^"]+)">(.*?)</Event>', body, re.S)}
    return elements, dispatch


def brain_commands(elements, dispatch):
    """(order, replies, task classes, task count, targets outside) per dispatcher order and per
    replying plan beside the dispatcher ("standing:<plan>"), walked inside the dispatcher's subtree."""
    rows = []
    for name, commands in dispatch.items():
        area = name.rsplit("/", 1)[0] + "/"
        started = {t for starts in commands.values() for t in starts}
        standing = sorted(e for e in elements if e.startswith(area) and "/" not in e[len(area):]
                          and e != name and e not in started)
        for command, starts in sorted(commands.items()) + [("standing:" + s[len(area):], [s]) for s in standing]:
            seen, outside, todo = set(), set(), list(starts)
            while todo:
                t = todo.pop()
                if t in seen or t == name:
                    continue
                if not t.startswith(area):
                    outside.add(t)
                    continue
                seen.add(t)
                if t in elements:
                    todo += elements[t][1]
            known = [elements[t] for t in seen if t in elements]
            replies = sorted({e[2] for e in known if e[2]})
            if command.startswith("standing:") and not replies:
                continue
            classes = sorted({e[0] for e in known} - {"CPlan", "CTaskSendDominoEvent"})
            rows.append((command, replies, classes, len(seen), sorted(outside)))
    return rows


def brain_sends(text):
    """(task path, event) for each CTaskSendDominoEvent in a decoded brain's source XML."""
    sends = []
    for chunk in text.split("<Task ")[1:]:
        head = re.match(r'Name="([^"]+)"\s+Class="CTaskSendDominoEvent"', chunk)
        event = re.search(r'<Parameter Name="DominoEvent" Value="([^"]*)"', chunk)
        if head and event:
            sends.append((head.group(1).lstrip(":"), event.group(1)))
    return sends


def mission_of(relpath):
    """'sidemissions/x.y.lua' -> 'x': the graph file's mission or system prefix."""
    return os.path.basename(relpath).split(".")[0]


def played(relpath):
    return not relpath.startswith(NOT_PLAYED) and not os.path.basename(relpath).startswith(NOT_PLAYED_PREFIX)


def lua_files(folder):
    for root, _, files in os.walk(folder):
        for f in files:
            if f.endswith(".lua") and not f.endswith(".debug.lua"):
                full = os.path.join(root, f)
                yield os.path.relpath(full, folder).replace(os.sep, "/").lower(), full


def read(path):
    with open(path, encoding="latin-1") as fh:
        return fh.read()


def write_tsv(path, header, rows):
    with open(path, "w", encoding="utf-8", newline="") as fh:
        fh.write("\t".join(header) + "\n")
        for row in rows:
            fh.write("\t".join(row) + "\n")


def load_bindings(path):
    globals_, methods = set(), defaultdict(list)
    with open(path, encoding="utf-8") as fh:
        for row in csv.DictReader(fh, delimiter="\t"):
            if row["namespace"]:
                methods[row["name"]].append(row["namespace"])
            else:
                globals_.add(row["name"])
    return globals_, methods


def main(gamefiles, bindings_path, brains_dir, outdir):
    globals_, methods = load_bindings(bindings_path)
    nodes, graphs = {}, {}
    for root in DOMINO_ROOTS:
        base = os.path.join(gamefiles, root)
        for rel, full in lua_files(os.path.join(base, "system")):
            nodes[os.path.splitext(rel)[0]] = full
        for rel, full in lua_files(os.path.join(base, "user")):
            graphs[rel] = full

    users = defaultdict(set)
    direct = Counter()
    entity_rows = []
    for rel, full in sorted(graphs.items()):
        if not played(rel):
            continue
        text = read(full)
        for box in graph_boxes(text):
            users[box].add(rel)
        entity_rows += [(eid, rel, mission_of(rel), var, "; ".join(uses)) for eid, var, uses in graph_entities(text)]
        code = strip_comments(text)
        direct.update({c for c in CALL.findall(code) if c in globals_})
        if EVENT.search(code):
            direct["RegisterEventCallback"] += 1

    rows, delayed_unmapped, flow_only = [], [], []
    for name in sorted(nodes):
        text = read(nodes[name])
        head, code = parse_header(text), parse_code(text, globals_, methods)
        missions = sorted({mission_of(g) for g in users.get(name, ())})
        if head["delayed"] and not code["waits"]:
            delayed_unmapped.append(name)
        if not (code["globals"] or code["methods"] or code["sends"]):
            flow_only.append(name)
        rows.append({
            "node": name, "category": head["category"], "text": head["text"],
            "control_in": ", ".join(head["ControlIn"]), "data_in": ", ".join(head["DataIn"]),
            "control_out": ", ".join(head["ControlOut"]), "delayed": ", ".join(head["delayed"]),
            "data_out": ", ".join(head["DataOut"]),
            "globals": ", ".join(code["globals"]), "methods": ", ".join(code["methods"]),
            "waits": ", ".join(code["waits"]), "sends": ", ".join(code["sends"]),
            "graphs": len(users.get(name, ())), "missions": len(missions), "examples": ", ".join(missions[:3]),
        })

    os.makedirs(outdir, exist_ok=True)
    out = os.path.join(outdir, "nodes.tsv")
    with open(out, "w", encoding="utf-8", newline="") as fh:
        writer = csv.DictWriter(fh, fieldnames=list(rows[0]), delimiter="\t", lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)

    write_tsv(os.path.join(outdir, "graph_entities.tsv"), ("id", "graph", "mission", "variable", "uses"), entity_rows)

    brain_rows, command_rows = [], []
    answers = defaultdict(set)
    for f in sorted(os.listdir(brains_dir)):
        if f.endswith(".source.xml"):
            brain = f[:-len(".source.xml")]
            text = read(os.path.join(brains_dir, f))
            brain_rows += [(event, brain, task) for task, event in brain_sends(text)]
            for cmd, replies, classes, count, outside in brain_commands(*brain_elements(text)):
                answers[cmd] |= set(replies)
                command_rows.append((brain, cmd, ", ".join(replies), ", ".join(classes), str(count), ", ".join(outside)))
    write_tsv(os.path.join(outdir, "brain_events.tsv"), ("event", "brain", "task"), sorted(brain_rows))
    write_tsv(os.path.join(outdir, "brain_commands.tsv"),
              ("brain", "command", "replies", "task_classes", "tasks", "leads_outside"), command_rows)
    awaited = set().union(*(events_of(r["waits"]) for r in rows))
    sent = {e for e, _, _ in brain_rows}
    standing = set().union(*(v for k, v in answers.items() if k.startswith("standing:")))
    unanswered = []
    for r in rows:
        commands = [s for s in r["sends"].split(", ") if s in answers]
        missing = events_of(r["waits"]) & sent - set().union(standing, *(answers[c] for c in commands))
        if commands and missing:
            unanswered.append("%s: %s" % (r["node"], ", ".join(sorted(missing))))

    played_graphs = sum(1 for g in graphs if played(g))
    print("%d nodes, %d graphs (%d played) -> %s" % (len(nodes), len(graphs), played_graphs, out))
    print("nodes with no engine contact: %d" % len(flow_only))
    print("nodes with a Delayed output and no wait found: %d %s" % (len(delayed_unmapped), delayed_unmapped))
    print("bindings played graphs call themselves, by graphs: %s" % direct.most_common())
    unused = sorted(n for n in nodes if not users.get(n))
    print("nodes no played graph uses: %d" % len(unused))
    print("brain tasks sending a Domino event: %d; awaited events a brain sends: %d of %d"
          % (len(brain_rows), len(awaited & sent), len(awaited)))
    print("events brains send that no node waits on: %s" % sorted(sent - awaited))
    ids = {r[0] for r in entity_rows}
    print("entity ids named by played graphs: %d distinct, in %d graphs" % (len(ids), len({r[1] for r in entity_rows})))
    print("brain commands and standing subtrees: %d rows, %d distinct" % (len(command_rows), len(answers)))
    print("node waits a brain sends, but neither from the node's command nor a standing subtree: %s" % unanswered)


if __name__ == "__main__":
    main(*sys.argv[1:5])
