"""A mod's dialogs as written in YAML: its settings, each dialog's lines and the flow through them."""
from dataclasses import dataclass, field
from pathlib import Path

import yaml

# The missions no retail bank of any character uses, by number and tag, so a bank under one clashes
# with nothing the game ships; see docs/docs/file-formats/bark-banks.md.
FREE_MISSIONS = {
    18: "A1GM02_SE01A", 54: "A2GM04_SE01A", 56: "A2GM04_SE02", 81: "A2SM08_SE02A", 83: "A2SM08_SE03A",
    84: "A2SM08_SE03B", 85: "A2SM09_SE02A", 87: "A2SM09_SE05A", 97: "A3SMXX_SE01H", 98: "A3SMXX_SE01M",
    99: "A3SMXX_SE02", 100: "A3SMXX_SE03", 101: "A3SMYY_SE01H", 102: "A3SMYY_SE01M", 103: "A3SMYY_SE02",
    104: "A3SMYY_SE03", 105: "ABW1", 106: "ABW2", 159: "A1GM02_SE01", 160: "A2GM04_SE01",
}

# The speaker tag each character's barks carry, for the characters a dialog NPC can be.
SPEAKERS = {
    2: "RL2", 3: "RC1", 4: "BL3", 6: "RL1", 7: "BC1", 8: "RW1", 9: "BL2", 10: "BL1", 11: "JRN", 12: "BW1",
    13: "RL3", 14: "MPG1", 17: "MDJ", 30: "AM1", 31: "AM2", 32: "GOA", 33: "GRA", 34: "GL2", 35: "GL1",
    36: "MAC", 37: "MCP", 38: "MCB", 39: "MUP", 40: "GRD", 42: "MAI", 43: "MKN", 44: "MPO", 45: "MPM",
    46: "MSU", 47: "MYK", 48: "GOB", 49: "GRB", 51: "BPC",
}

MAX_CHOICES = 5


class DialogError(Exception):
    """A dialog that cannot be built, with the file and the YAML line it is about."""


@dataclass
class Line:
    name: str
    audio: Path
    text: str
    gesture: str = ""
    emotion: str = "relaxed"


@dataclass
class Step:
    """One step of a flow: say a line, choose among branches, give diamonds, fire an outcome, or end."""
    kind: str
    value: object = None
    branches: list = field(default_factory=list)


@dataclass
class Choice:
    text: str
    then: list


@dataclass
class Dialog:
    name: str
    npc: str
    character: int
    lines: dict
    flow: list
    goodbye: str
    outcomes: list
    source: Path
    # The leaving answer's text when this dialog words it its own way, else Dialog System's Goodbye.
    goodbye_text: str = ""


@dataclass
class Settings:
    mod: str
    sounds: int
    missions: list


def _fail(source, node, message):
    line = getattr(getattr(node, "start_mark", None), "line", None)
    where = f"{source}:{line + 1}" if line is not None else str(source)
    raise DialogError(f"{where}: {message}")


def _compose(path):
    """The YAML both as plain data and as nodes, the nodes kept for the line numbers in errors."""
    text = path.read_text(encoding="utf-8")
    return yaml.safe_load(text), yaml.compose(text)


def _child(node, key):
    if isinstance(node, yaml.MappingNode):
        for k, v in node.value:
            if k.value == key:
                return v
    return node


def load_settings(folder):
    path = folder / "dialogs" / "settings.yaml"
    data, node = _compose(path)
    try:
        settings = Settings(str(data["mod"]), int(data["sounds"]), [int(m) for m in data["missions"]])
    except (KeyError, TypeError, ValueError) as error:
        _fail(path, node, f"settings need mod, sounds and missions ({error})")
    for mission in settings.missions:
        if mission not in FREE_MISSIONS:
            _fail(path, _child(node, "missions"), f"mission {mission} is not one of {sorted(FREE_MISSIONS)}")
    if not 0 < settings.sounds < 0x100:
        _fail(path, _child(node, "sounds"), "sounds is the mod's two-byte prefix, below 0x0100")
    return settings


def _steps(items, node, dialog, source):
    if not isinstance(items, list) or not items:
        _fail(source, node, "a flow is a non-empty list of steps")
    steps = []
    for item, item_node in zip(items, node.value):
        if not isinstance(item, dict) or len(item) != 1:
            _fail(source, item_node, "each step is one of say, choose, give_diamonds, outcome, end")
        kind, value = next(iter(item.items()))
        value_node = _child(item_node, kind)
        if kind == "say":
            if value not in dialog["lines"]:
                _fail(source, value_node, f"no line named {value}")
            steps.append(Step("say", value))
        elif kind == "choose":
            if not isinstance(value, list) or not 0 < len(value) <= MAX_CHOICES:
                _fail(source, value_node, f"a choice has 1 to {MAX_CHOICES} answers, and Goodbye is added")
            choices = []
            for answer, answer_node in zip(value, value_node.value):
                if not isinstance(answer, dict) or "text" not in answer:
                    _fail(source, answer_node, "an answer has a text, and then the steps it leads to")
                then = answer.get("then") or []
                choices.append(Choice(str(answer["text"]),
                                      _steps(then, _child(answer_node, "then"), dialog, source) if then else []))
            steps.append(Step("choose", branches=choices))
        elif kind == "give_diamonds":
            if not isinstance(value, int) or value < 1:
                _fail(source, value_node, "give_diamonds takes a count of 1 or more")
            steps.append(Step("give_diamonds", value))
        elif kind == "outcome":
            steps.append(Step("outcome", str(value)))
        elif kind == "end":
            steps.append(Step("end"))
        else:
            _fail(source, item_node, f"unknown step {kind}")
    return steps


def _outcomes(steps):
    for step in steps:
        if step.kind == "outcome":
            yield step.value
        for choice in step.branches:
            yield from _outcomes(choice.then)


def load_dialog(path):
    data, node = _compose(path)
    for key in ("dialog", "npc", "lines", "flow", "goodbye"):
        if key not in data:
            _fail(path, node, f"a dialog needs {key}")
    npc = data["npc"]
    npc_node = _child(node, "npc")
    if not isinstance(npc, dict) or "id" not in npc:
        _fail(path, npc_node, "npc needs its id, the placed entity's disEntityId")
    character = int(npc.get("character", 33))
    if character not in SPEAKERS:
        _fail(path, npc_node, f"character {character} has no speaker tag")
    lines = {}
    for name, line in data["lines"].items():
        line_node = _child(_child(node, "lines"), name)
        if not isinstance(line, dict) or "audio" not in line or "text" not in line:
            _fail(path, line_node, f"line {name} needs audio and text")
        audio = (path.parent / line["audio"]).resolve()
        if not audio.exists():
            _fail(path, line_node, f"line {name}: no audio file {audio}")
        lines[name] = Line(name, audio, str(line["text"]), str(line.get("gesture", "")),
                           str(line.get("emotion", "relaxed")))
    if data["goodbye"] not in lines:
        _fail(path, _child(node, "goodbye"), f"goodbye names no line: {data['goodbye']}")
    flow = _steps(data["flow"], _child(node, "flow"), data, path)
    return Dialog(str(data["dialog"]), str(npc["id"]), character, lines, flow, str(data["goodbye"]),
                  sorted(set(_outcomes(flow))), path, str(data.get("goodbye_text", "")))


def load(folder):
    """The mod's settings and its dialogs, in file-name order so every build numbers them alike."""
    folder = Path(folder)
    settings = load_settings(folder)
    dialogs = [load_dialog(p) for p in sorted((folder / "dialogs").glob("*.yaml")) if p.name != "settings.yaml"]
    if len(dialogs) > len(settings.missions):
        raise DialogError(f"{folder}: {len(dialogs)} dialogs and only {len(settings.missions)} missions in settings")
    names = [d.name for d in dialogs]
    if len(set(names)) != len(names):
        raise DialogError(f"{folder}: two dialogs share a name")
    return settings, dialogs
