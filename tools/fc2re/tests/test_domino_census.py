# Tests for domino_census, run without a JVM or game files.

import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))

from domino_census import (brain_commands, brain_elements, brain_sends, graph_boxes, graph_entities,
                           parse_code, parse_header, played)

GLOBALS = {"StartVehicleFollowPath", "GetInvalidEntityId", "CScriptCallbackSystem_GetInstance", "GetBuddiesManager"}
METHODS = {"RegisterEventCallback": ["CScriptCallbackSystem"], "RemoveCallback": ["CScriptCallbackSystem"],
           "SetWaterLevel": ["CDominoWaterLevelManager", "CSector"], "SpawnBuddy": ["CBuddiesManager"]}

# A node waiting on a named engine event, its pins in the reflection header.
FOLLOW = '''
-- DOMINO REFLECTION BOX START
-- <Display Category="Pawns" Text="VehicleFollowPath"/>
-- <ControlIn  Name="Start"/>
-- <DataIn     Name="Vehicle"     Type="Nomad|entity"/>
-- <ControlOut Name="Out"/>
-- <ControlOut Name="Finished"    Delayed="true"/>
-- DOMINO REFLECTION BOX END
function VehicleFollowPath:Start()
    -- StopVehicleFollowPath(self.Vehicle);  a comment, not a call
    self.id = CScriptCallbackSystem_GetInstance():RegisterEventCallback(self.Vehicle, self, "Event_Finished", "FollowScriptedPathFinished");
    StartVehicleFollowPath(self.Vehicle, self.Path, self.Speed, 0, 0);
end
'''

# Event names may hold spaces; a method two classes register narrows to the class the node reaches.
LISTENER = '''
function L:Enable()
    instance = CScriptCallbackSystem_GetInstance();
    self.a = instance:RegisterEventCallback(self.Pawn, self, "Event_Enter", "get in vehicle");
    GetBuddiesManager():SpawnBuddy(self.Buddy);
    CDominoWaterLevelManager_GetInstance():SetWaterLevel(self.Level);
    CDominoManager_GetInstance():SendRegisteredEventToEntity(self.Trigger, "CBaseTriggerComponent_SetEnabled");
end
'''

FLOW = '''
-- <Display Category="Script Flow" Text="Delay"/>
-- <ControlOut Name="TimeElapsed"  Delayed="true"/>
function Delay:Start()
    self.id = CDominoDelayManager_GetInstance():CreateDelay(self, self.Seconds);
end
'''


def test_header_lists_pins_and_delayed_outputs():
    head = parse_header(FOLLOW)
    assert (head["category"], head["text"]) == ("Pawns", "VehicleFollowPath")
    assert head["ControlIn"] == ["Start"] and head["DataIn"] == ["Vehicle"]
    assert head["ControlOut"] == ["Out", "Finished"] and head["delayed"] == ["Finished"]


def test_code_finds_bindings_and_the_awaited_event():
    code = parse_code(FOLLOW, GLOBALS, METHODS)
    assert code["globals"] == ["CScriptCallbackSystem_GetInstance", "StartVehicleFollowPath"]
    assert code["methods"] == ["CScriptCallbackSystem:RegisterEventCallback"]
    assert code["waits"] == ["event:FollowScriptedPathFinished"]


def test_spaced_event_narrowed_method_and_sent_component_event():
    code = parse_code(LISTENER, GLOBALS, METHODS)
    assert code["waits"] == ["event:get in vehicle"]
    assert "CDominoWaterLevelManager:SetWaterLevel" in code["methods"]
    assert "CSector:SetWaterLevel" not in code["methods"]
    assert "CBuddiesManager:SpawnBuddy" in code["methods"]
    assert code["sends"] == ["CBaseTriggerComponent_SetEnabled"]


def test_timer_wait_and_no_engine_binding():
    code = parse_code(FLOW, GLOBALS, METHODS)
    assert code["waits"] == ["timer"] and code["globals"] == []


def test_graph_boxes_and_played_graphs():
    text = 'cbox:RegisterBox("Domino/System/PlaySound.lua");\ncbox:RegisterBox("Domino/System/Delay.lua");'
    assert graph_boxes(text) == {"playsound", "delay"}
    assert played("a1lm01_copkiller.a1lm01_mission.lua")
    assert not played("gyms/gym_x.gym_x.lua") and not played("ubidays.techdemo.lua")


def test_brain_sends_reads_the_event_of_each_send_task():
    text = '''
  <Task Name="::SC/Brain/MoveTo/SendSuccess" Class="CTaskSendDominoEvent" Looping="0">
    <Parameter Name="DominoEvent" Value="MoveToFinished" />
  </Task>
  <Task Name="::SC/Brain/Idle" Class="CTaskIdle" Looping="0">
    <Parameter Name="DominoEvent" Value="NotASend" />
  </Task>'''
    assert brain_sends(text) == [("SC/Brain/MoveTo/SendSuccess", "MoveToFinished")]


def test_graph_entities_by_box_by_variable_and_by_path():
    text = '''
    self[33] = cbox:CreateBox("Domino/System/ConvoyMission.lua");
    self[64] = cbox:CreateBox("Domino/System/HealthEvents.lua");
    self[33].ConvoyEntity = "2054397386406494860";
    self.Brother = "2053566035455383012";
    self[64].Pawn = self.Brother;
    Boxes[PathID("Domino/System/SetEntity.lua")].Entity = "2056542730479269712";
    -- self[9].Old = "2050000000000000001";
    '''
    assert sorted(graph_entities(text)) == [
        ("2053566035455383012", "Brother", ["healthevents.Pawn"]),
        ("2054397386406494860", "", ["convoymission.ConvoyEntity"]),
        ("2056542730479269712", "", ["setentity.Entity"]),
    ]


# A dispatcher answering MoveTo through a plan, and a standing plan that replies on its own.
BRAIN = '''
<Task Name="::B/RunDomino/Check1" Class="CTaskCheckDominoData" Looping="0">
  <Event Name="MoveTo"><Connection Target="::B/RunDomino/MoveTo" TargetAnchor="Start" /></Event>
</Task>
<Plan Name="::B/RunDomino/MoveTo" Class="CPlan" Looping="0">
  <Anchor Name="OnStart"><Connection Target="::B/RunDomino/MoveTo/Path" TargetAnchor="Start" /></Anchor>
  <Exit Name="Failure"><Connection Target="::B/Combat" TargetAnchor="Start" /></Exit>
  <Add Task="::B/RunDomino/MoveTo/Path" />
  <Add Task="::B/RunDomino/MoveTo/Done" />
</Plan>
<Task Name="::B/RunDomino/MoveTo/Path" Class="CTaskPathFollow" Looping="0">
  <Exit Name="Success"><Connection Target="::B/RunDomino/MoveTo/Done" TargetAnchor="Start" /></Exit>
</Task>
<Task Name="::B/RunDomino/MoveTo/Done" Class="CTaskSendDominoEvent" Looping="0">
  <Parameter Name="DominoEvent" Value="MoveToFinished" />
</Task>
<Plan Name="::B/RunDomino/Checks" Class="CPlan" Looping="0">
  <Add Task="::B/RunDomino/Checks/Seen" />
</Plan>
<Task Name="::B/RunDomino/Checks/Seen" Class="CTaskSendDominoEvent" Looping="0">
  <Parameter Name="DominoEvent" Value="EnterFOV" />
</Task>
'''


def test_brain_commands_walk_from_the_dispatcher_and_keep_standing_plans():
    rows = brain_commands(*brain_elements(BRAIN))
    assert rows == [
        ("MoveTo", ["MoveToFinished"], ["CTaskPathFollow"], 3, ["::B/Combat"]),
        ("standing:Checks", ["EnterFOV"], [], 2, []),
    ]


if __name__ == "__main__":
    tests = [v for k, v in sorted(globals().items()) if k.startswith("test_")]
    for t in tests:
        t()
    print("%d tests passed" % len(tests))
