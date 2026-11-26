"""Builds Wildlife Overhaul's Far Cry 3 animals into the layer: build_fc3.py [animal...].

Each animal takes a Far Cry 3 donor's rig, mesh, textures and clips, converted with jackall-cli, a copy
of a Far Cry 2 animal's movement branches under its own animation species, the clips registered in
every world's depload, and its archetype pointed at all of it. Far Cry 3's files come from the main
tree's tmp/derived/fc3-animals, the hyena's from tmp/derived/fc3proto-animals, Far Cry 2's from tmp/gamefiles.
"""
import argparse
import io
import re
import shutil
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

import numpy as np
from PIL import Image, ImageChops
from scipy import ndimage

HERE = Path(__file__).resolve().parent
MOD = HERE.parent
REPO = MOD.parents[1]
sys.path.insert(0, str(REPO / "scripts"))
from entity_fragments import path_id  # noqa: E402

LAYER = MOD / "layer" / "mods"
CLI = REPO / "tools/JackAll/src/JackAll.Cli/bin/Release/net10.0/jackall-cli.exe"
MAIN = Path(subprocess.run(["git", "-C", str(REPO), "rev-parse", "--path-format=absolute", "--git-common-dir"],
                           capture_output=True, text=True, check=True).stdout.strip()).parent
FC3 = MAIN / "tmp/derived/fc3-animals/fc3_main/graphics"
# The Xbox 360 prototype of 28 Sep 2012, and its textures untiled (tmp/derived/fc3proto-animals/INVENTORY.md).
FC3_PROTO = MAIN / "tmp/derived/fc3proto-animals/2012-09-28/multicommon/graphics"
FC3_PROTO_TEXTURES = MAIN / "tmp/derived/fc3proto-animals/untiled"
FC2 = MAIN / "tmp/gamefiles"
TEXCONV = MAIN / "tools/third-party/FCBConverter/texconv.exe"
LUMA = np.array([0.3, 0.59, 0.11], np.float32)
# Boxes of the tiger's 1024² diffuse kept as painted when its stripes go (x0, y0, x1, y1): the eye, the nose and
# mouth, the tail's black tip, and the eye, nose and mouth inserts.
TIGER_FEATURES = [(378, 632, 422, 668), (285, 700, 410, 790), (430, 880, 485, 1000), (490, 920, 1024, 1024)]
# A lioness's coat, as an 8-bit HSV hue.
TAWNY_HUE = 24
MOVEMGR = FC2 / "common/graphics/move/movemgr.bin"

# The Far Cry 2 install whose shaders xbm set checks a material against, read only.
GAME = Path(r"C:\Games\Far Cry 2")
ANIMAL_SPECIES = 27
WORLDS = {
    "world1": FC2 / "worlds/worlds/worlds/world1/generated/world1_depload.dat",
    "world2": FC2 / "worlds/worlds/worlds/world2/generated/world2_depload.dat",
    "testrange": REPO / "mods/DevTools/layer/mods/worlds/testrange/generated/testrange_depload.dat",
}

# The goat's materials and ragdoll, which the new animals' are made from.
GOAT_FUR = FC2 / "worlds/worlds/graphics/_materials/aamancio-m-2007111358329298.xbm"
GOAT_EYE = FC2 / "worlds/worlds/graphics/_materials/cromagnoli-m-2008060656715829.xbm"
GOAT_RAGDOLL = FC2 / "worlds/worlds/graphics/characters/animals/goat/goat_ragdoll.hkx"
# The birds' material, Generic: a flock's materials and alpha-tested fur cards are made from it.
BIRD = FC2 / "worlds/worlds/graphics/_materials/ycloutier-m-2007101639612180.xbm"
# Fur cards and flocks lose the birds' shine: their white specular map lit strands and dark birds white in the sun.
NO_SHINE = {"SpecularColor1": "0", "SpecularColorBase": "0"}
# A fur card drawn alpha-tested by Generic, since Skin draws cards solid.
FUR_CARD = {"AlphaTestEnabled": "1", "VertexColorEnabled": "0", **NO_SHINE}
# The Skin shader tints by vertex colour, which Far Cry 3 used for something else.
SKIN_TINT = {"PalmColor": "1", "SkinColor": "1"}
# Every new animal's movement branches are the goat's, cloned onto its own species with its own clips.
DONOR_SPECIES = 4
DONOR_CLIPS = r"graphics\characters\animals\goat\animations\goat_fulb_{}_nowep_i1.mab"

# The zebra's alert and death banks, which a new voice copies its event and sample words from.
ZEBRA_ALERT = FC2 / "worlds/worlds/soundbinary/004b2872.spk"
ZEBRA_DEATH = FC2 / "worlds/worlds/soundbinary/004b2873.spk"
FC3_SOUNDS = MAIN / "tmp/derived/fc3-sounds/fc3_main/soundbinary"
# The mod's own sound ids, 0x00FFCCCC, counted up with no gaps (docs/docs/modding/editing-sound-banks.md).
FIRST_SOUND_ID = 0x00FF0000

# The animals' state machine, which an action enters from idle on its signal and leaves back to idle.
GOSM = FC2 / "worlds/worlds/scripts/game/objects/animals/statemachine/animalquadruped.gosm.xml"
GOSM_STATES = "::Animal Quadruped/Animation Track/Basic Behavior/States/"
GOSM_SINK = ('\r\n\t\t<Sink Name="{state}" Start="0" End="100">\r\n'
             '\t\t\t<Connection Target="{states}{state}" Signal="{signal}" />\r\n\t\t</Sink>')
GOSM_ACTION_STATE = '\r\n'.join([
    '\t<State FullName="{states}{state}" Type="CGOStateAnim">',
    '\t\t<Parameter Name="groups" />',
    '\t\t<Parameter Name="duration" Value="0" />',
    '\t\t<Parameter Name="signalpriorities" />',
    '\t\t<Parameter Name="forceAnim" Value="0" />',
    '\t\t<Parameter Name="animStateID" Value="{state}" />',
    '\t\t<Parameter Name="MoveLayer" Value="-1" />',
    '\t\t<Connection Target="{states}Idle" />',
    '\t</State>'])

# A MOVE state playing one clip once, for one species, as a MOVE fragment; any other species does nothing.
ONE_SHOT_STATE = """<MoveState state="{state}" class="CMoveState">
  <ver n="CMoveState" v="2" />
  <ver n="CMoveBaseState" v="5" />
  <ver n="CMoveObject" v="1" />
  <null n="CMoveCriteria" />
  <ver n="CMoveDescriptorGroup" v="2" />
  <obj n="CMoveDescriptor" class="CMoveGroup" id="1">
    <ver n="CMoveObject" v="1" />
    <obj n="CMoveCriteria" class="CMoveCriteriaEnumEqual" id="2">
      <ver n="CMoveCriteriaEnum" v="1" />
      <s32 n="m_Value" v="{species}" />
      <ver n="CMoveCriteria" v="4" />
      <u8 n="m_eValueID" v="27" />
      <ver n="CMoveObject" v="1" />
      <s32 n="m_logicOperator" v="0" />
    </obj>
    <null n="CMoveCriteria" />
    <ver n="CMoveDescriptorGroup" v="2" />
    <obj n="CMoveDescriptor" class="CMoveDefParameter" id="3">
      <ver n="CMoveDefParameter" v="25" />
      <f32 n="m_flStartTime" v="0" />
      <f32 n="m_flStopTime" v="0" />
      <f32 n="m_flCutTime" v="0" />
      <u32 n="m_dwBlendType" v="4278211602" />
      <f32 n="m_flBlendTime" v="0.13" />
      <f32 n="m_flMultiplier" v="1" />
      <ver n="CMoveObject" v="1" />
      <null n="CMoveCriteria" />
      <ver n="CMoveDescriptorGroup" v="2" />
      <null n="CMoveDescriptor" />
      <null n="CTransitionLink" />
      <null n="CNotInterruptibleLink" />
      <ver n="CBaseAnimGroup" v="9" />
      <f32 n="m_flAnimGroupValue" v="0" />
      <null n="CAnimTech" />
      <f32 n="m_headLookAtEnable" v="0" />
      <u8 n="m_livePostureEnable" v="0" />
      <s32 n="m_weaponOffsetMode" v="1" />
      <u8 n="m_destructiveLookat" v="1" />
      <u8 n="m_fInterruptible" v="0" />
      <u8 n="m_dropEventsOutsideRange" v="0" />
      <f32 n="m_physicsMuscleIntensity" v="100" />
      <s32 n="m_loopOverride" v="0" />
      <u8 n="m_categoryOverride" v="255" />
      <s32 n="m_cutBehaviour" v="1" />
      <u8 n="m_motionOrientationCorrection" v="0" />
      <f32 n="m_lastAnimDataDuration" v="-1" />
      <u32 n="m_animNameHash" v="{clip}" />
      <u8 n="m_bodyPartAvailability" v="255" />
      <u8 n="m_lowerBodyProgressState" v="0" />
      <u8 n="m_ragdollController" v="0" />
      <u8 n="m_displacementMode" v="0" />
      <u32 n="m_package" v="4294967295" />
      <u8 n="m_poseInfoForPMS" v="255" />
    </obj>
    <null n="CMoveDescriptor" />
    <null n="CTransitionLink" />
    <null n="CNotInterruptibleLink" />
    <ver n="CMoveGroup" v="1" />
    <u8 n="m_branchEnable" v="1" />
  </obj>
  <obj n="CMoveDescriptor" class="CDoNothing" id="4">
    <ver n="CMoveObject" v="1" />
    <null n="CMoveCriteria" />
    <ver n="CMoveDescriptorGroup" v="2" />
    <null n="CMoveDescriptor" />
    <null n="CTransitionLink" />
    <null n="CNotInterruptibleLink" />
  </obj>
  <null n="CMoveDescriptor" />
  <null n="CTransitionLink" />
  <null n="CNotInterruptibleLink" />
  <u32 n="m_stateNameHash" v="{state}" />
  <u32 n="aliasID" v="4294967295" />
</MoveState>
"""

ANIMALS = {
    # Far Cry 3's cut hyena, whole in the Xbox 360 prototype.
    "hyena": {
        "folder": r"graphics\characters\animals\hyena",
        "rig": FC3_PROTO / "__fc3_graphics/_common/characters/animals/hyena/hips_ref.skeleton",
        "ragdoll": FC3_PROTO / "__fc3_graphics/_common/characters/animals/hyena/hyena_ragdoll.hkx",
        "mesh": FC3_PROTO / "__fc3_graphics/_common/characters/animals/hyena/hyena.xbg",
        "textures": FC3_PROTO_TEXTURES / "hyena",
        # Each texture from a Far Cry 3 one by name, or ("multiply", diffuse, pattern), ("normal", Xbox 360 normal
        # map) or ("flat", rgb).
        "texture_names": {"hyena_d": "hyena_d", "hyena_n": ("normal", "hyena_n"), "hyena_m": "hyena_m",
                          "hyena_eye_d": "hyena_eye_d"},
        # Each a Far Cry 2 material with its textures swapped and values set:
        # (name, template .xbm, {texture key: texture name}, {key: value}).
        "materials": {
            "hyena_fur": ("HYENA_FUR", GOAT_FUR, {"SkinTexture": "hyena_d", "NormalTexture1": "hyena_n",
                                                  "MaskTexture1": "hyena_m"}, SKIN_TINT),
            # The mane and tail: cards cut out by the diffuse's alpha.
            "hyena_mane": ("HYENA_MANE", BIRD, {"DiffuseTexture1": "hyena_d"}, FUR_CARD),
            "hyena_eye": ("HYENA_EYE", GOAT_EYE, {"DiffuseTexture1": "hyena_eye_d"}, {}),
        },
        # Its slots draw the eyes, the mane and tail, and the body, whatever the mesh names them.
        "mesh_materials": ["hyena_eye", "hyena_mane", "hyena_fur"],
        # Archetype sound field: (Far Cry 3 bank, the random container in it, the retail bank whose words to copy).
        # Far Cry 3 never gave the hyena a voice: these are its rabid dog's.
        "voice": {
            "sndAlertSound": ("0016dcc3", "0x001a42a1", ZEBRA_ALERT),
            "sndDeathSound": ("001ae4c1", "0x001ae4bf", ZEBRA_DEATH),
        },
        "clips": FC3_PROTO / "characters/_common/animations/animals/hyena",
        "species": 7,
        "clip_map": {
            "idle_+000fw": "hyena_fulb_idlecycle_+000fw_nowep",
            "eat_+000fw": "hyena_fulb_eat01_+000fw_nowep",
            "eat_+180bk": "hyena_fulb_eat02_+000fw_nowep",
            "headtwitch_+000fw": "hyena_fulb_yawn_stp",
            "lookat_+000fw": "hyena_fulb_alertcycle_+000fw_nowep",
            "lookat_+090rt": "hyena_fulb_attackturn_+090rt_nowep",
            "lookat_-090lt": "hyena_fulb_attackturn_-090lt_nowep",
            "walkcycle_+000fw": "hyena_fulb_walkcycle_+000fw_nowep",
            "walkcyclefast_+000fw": "hyena_fulb_jogcycle_+000fw_nowep",
            "walkturn_+090rt": "hyena_fulb_walkturn_+090rt_nowep",
            "walkturn_-090lt": "hyena_fulb_walkturn_-090lt_nowep",
            "walkturnfast_+090rt": "hyena_fulb_jogturn_+090rt_nowep",
            "walkturnfast_-090lt": "hyena_fulb_jogturn_-090lt_nowep",
            "runcycle_+000fw": "hyena_fulb_sprintcycle_+000fw_nowep",
            "runturn_+090rt": "hyena_fulb_sprintturn_+090rt_nowep",
            "runturn_-090lt": "hyena_fulb_sprintturn_-090lt_nowep",
        },
        # One-shot moves the brain starts with start_<animal>_<action>: {action: (Far Cry 3 clip, the donor clip
        # whose depload entries the new one joins)}. "die" is an animal's own death clip, played under the ragdoll
        # control "death_ragdoll" gives; without one it dies into its ragdoll as retail animals do.
        "actions": {"bite": ("hyena_fulb_closeattack_success_+000fw_nowep", "runcycle_+000fw"),
                    "die": ("hyena_fulb_die_+000fw_nowep", "runcycle_+000fw")},
        "death_ragdoll": 3,
        "archetype": "Animals/DLC/Hyena.xml",
    },
    "snake": {
        "folder": r"graphics\characters\animals\snake",
        "rig": FC3 / "__fc3_graphics/_common/characters/animals/snake/hips_ref.skeleton",
        "ragdoll": FC3 / "__fc3_graphics/_common/characters/animals/snake/snake_01_ragdoll.hkx",
        "mesh": FC3 / "__fc3_graphics/_common/characters/animals/snake/snake_01.xbg",
        "textures": FC3 / "__fc3_graphics/_common/_textures/characters/animals/snake",
        # Far Cry 3's Snake_02 material: a grey skin tinted by a blotched pattern.
        "texture_names": {"snake_d": ("multiply", "snake_03_d", "snake_pattern01"), "snake_n": "snake_01_n",
                          "snake_m": "snake_03_m"},
        "materials": {
            "snake_skin": ("SNAKE_SKIN", GOAT_FUR, {"SkinTexture": "snake_d", "NormalTexture1": "snake_n",
                                                    "MaskTexture1": "snake_m"},
                           SKIN_TINT),
        },
        "mesh_materials": ["snake_skin", "snake_skin"],
        # The hiss its alert clips play, and its death; each bank's samples all one random pick.
        "voice": {
            "sndAlertSound": ("001a4077", None, ZEBRA_ALERT),
            "sndDeathSound": ("001ae3a4", None, ZEBRA_DEATH),
        },
        "clips": FC3 / "characters/_common/animations/animals/snake",
        "species": 8,
        # A snake neither grazes nor walks: it lies coiled, rears to look, and slithers at every speed.
        "clip_map": {
            "idle_+000fw": "snake_fulb_idlecycle_+000fw_nowep",
            "eat_+000fw": "snake_fulb_idlecycle_+000fw_nowep",
            "eat_+180bk": "snake_fulb_idlecycle_+000fw_nowep",
            "headtwitch_+000fw": "snake_fulb_idlecycle_+000fw_nowep",
            "lookat_+000fw": "snake_fulb_alert_+000fw_nowep",
            "lookat_+090rt": "snake_fulb_alert_+090rt_nowep",
            "lookat_-090lt": "snake_fulb_alert_-090lt_nowep",
            "walkcycle_+000fw": "snake_fulb_sprint_+000fw_nowep",
            "walkcyclefast_+000fw": "snake_fulb_sprint_+000fw_nowep",
            "walkturn_+090rt": "snake_fulb_sprintturn_+090rt_nowep",
            "walkturn_-090lt": "snake_fulb_sprintturn_-090lt_nowep",
            "walkturnfast_+090rt": "snake_fulb_sprintturn_+090rt_nowep",
            "walkturnfast_-090lt": "snake_fulb_sprintturn_-090lt_nowep",
            "runcycle_+000fw": "snake_fulb_sprint_+000fw_nowep",
            "runturn_+090rt": "snake_fulb_sprintturn_+090rt_nowep",
            "runturn_-090lt": "snake_fulb_sprintturn_-090lt_nowep",
        },
        "actions": {"strike": ("snake_fulb_attack_+000fw_nowep", "runcycle_+000fw"),
                    "die": ("snake_fulb_die_+000fw_nowep", "runcycle_+000fw")},
        # Under every control that wakes its ragdoll (1 to 3) the converted ragdoll flings the dead snake into the
        # air; under 0 it lies still in its last pose, the death clip unplayed.
        "death_ragdoll": 0,
        "archetype": "Animals/DLC/Snake.xml",
    },
    "ostrich": {
        "folder": r"graphics\characters\animals\ostrich",
        "rig": FC3 / "__fc3_graphics/_common/characters/animals/cassowary/pelvis_ref.skeleton",
        "ragdoll": FC3 / "__fc3_graphics/_common/characters/animals/cassowary/cassowary_ragdoll.hkx",
        "mesh": FC3 / "__fc3_graphics/_common/characters/animals/cassowary/cassowary.xbg",
        "textures": FC3 / "__fc3_graphics/_common/_textures/characters/animals/cassowary",
        "texture_names": {"ostrich_d": "cassowary_d", "ostrich_n": "cassowary_n", "ostrich_m": "cassowary_m"},
        "materials": {
            "ostrich_skin": ("OSTRICH_SKIN", GOAT_FUR, {"SkinTexture": "ostrich_d", "NormalTexture1": "ostrich_n",
                                                        "MaskTexture1": "ostrich_m"},
                             SKIN_TINT),
        },
        "mesh_materials": ["ostrich_skin", "ostrich_skin"],
        # Its alert call, and for its death the grunts of its close attacks: Far Cry 3's cassowary dies with the dog's yelps.
        "voice": {
            "sndAlertSound": ("00195c10", None, ZEBRA_ALERT),
            "sndDeathSound": ("00195c0f", None, ZEBRA_DEATH),
        },
        "clips": FC3 / "characters/_common/animations/animals/cassowary",
        "species": 9,
        "clip_map": {
            "idle_+000fw": "cassowary_fulb_idlecycle_+000fw_nowep",
            "eat_+000fw": "cassowary_fulb_eat_+180bk_nowep",
            "eat_+180bk": "cassowary_fulb_eat_+180bk_nowep",
            "headtwitch_+000fw": "cassowary_fulb_cleanfeather_+000fw_nowep",
            "lookat_+000fw": "cassowary_fulb_alert_+000fw_nowep",
            "lookat_+090rt": "cassowary_fulb_alert_+090rt_nowep",
            "lookat_-090lt": "cassowary_fulb_alert_-090lt_nowep",
            "walkcycle_+000fw": "cassowary_fulb_walkcycle_+000fw_nowep",
            "walkcyclefast_+000fw": "cassowary_fulb_jogcycle_+000fw_nowep",
            "walkturn_+090rt": "cassowary_fulb_walkturn_+090rt_nowep",
            "walkturn_-090lt": "cassowary_fulb_walkturn_-090lt_nowep",
            "walkturnfast_+090rt": "cassowary_fulb_jogturn_+090rt_nowep",
            "walkturnfast_-090lt": "cassowary_fulb_jogturn_-090lt_nowep",
            "runcycle_+000fw": "cassowary_fulb_runcycle_+000fw_nowep",
            "runturn_+090rt": "cassowary_fulb_runcycleturn_+090rt_nowep",
            "runturn_-090lt": "cassowary_fulb_runcycleturn_-090lt_nowep",
        },
        "actions": {"kick": ("cassowary_fulb_attack_success_+000fw_nowep", "runcycle_+000fw"),
                    "die": ("cassowary_fulb_die_+000fw_nowep", "runcycle_+000fw")},
        # Its own death clip, then its ragdoll, as Far Cry 2's NPC deaths play (control 3); the ragdoll alone falls
        # into a tangle of upturned legs.
        "death_ragdoll": 3,
        "archetype": "Animals/DLC/Ostrich.xml",
    },
    # A lioness: Far Cry 3's Sumatran tiger, lion-sized, its stripes painted out.
    "lion": {
        "folder": r"graphics\characters\animals\lion",
        "rig": FC3 / "__fc3_graphics/_common/characters/animals/sumatran_tiger/hips_ref.skeleton",
        "ragdoll": FC3 / "__fc3_graphics/_common/characters/animals/sumatran_tiger/sumatran_tiger_ragdoll.hkx",
        "mesh": FC3 / "__fc3_graphics/_common/characters/animals/sumatran_tiger/sumatran_tiger.xbg",
        "textures": FC3 / "__fc3_graphics/_common/_textures/characters/animals/sumatran_tiger",
        "texture_names": {"lion_d": ("lioness", "sumatran_tiger_d"), "lion_n": "sumatran_tiger_n",
                          "lion_m": "sumatran_tiger_m", "lion_eye_d": "sumatran_tiger_eye_d",
                          "lion_ruff_d": ("fur", "sumatran_tiger_fur_d", (176, 138, 88))},
        "materials": {
            "lion_fur": ("LION_FUR", GOAT_FUR, {"SkinTexture": "lion_d", "NormalTexture1": "lion_n",
                                                "MaskTexture1": "lion_m"},
                         SKIN_TINT),
            # Fur fringes under the belly and on the cheeks: cards whose strands are the texture's alpha.
            "lion_ruff": ("LION_RUFF", BIRD, {"DiffuseTexture1": "lion_ruff_d"},
                          FUR_CARD),
            "lion_eye": ("LION_EYE", GOAT_EYE, {"DiffuseTexture1": "lion_eye_d"}, {}),
        },
        "mesh_materials": ["lion_eye", "lion_ruff", "lion_fur"],
        # Its pounce roars, played as it pounces, and its close-attack snarls for its death.
        "voice": {
            "sndAlertSound": ("001aa580", None, ZEBRA_ALERT),
            "sndDeathSound": ("001aa57b", None, ZEBRA_DEATH),
        },
        "clips": FC3 / "characters/_common/animations/animals/sumatran_tiger",
        "species": 10,
        # The tiger has no sneak: it stalks at its walk, the fast walk being the pace its brain stalks at.
        "clip_map": {
            "idle_+000fw": "tiger_fulb_idle_01_+000fw_nowep",
            "eat_+000fw": "tiger_fulb_eat02_standcycle_+000fw_nowep",
            "eat_+180bk": "tiger_fulb_eat02_standcycle_+000fw_nowep",
            "headtwitch_+000fw": "tiger_fulb_lookaround_nowep",
            "lookat_+000fw": "tiger_fulb_alert_+000fw_nowep",
            "lookat_+090rt": "tiger_fulb_alertright_+090rt_nowep",
            "lookat_-090lt": "tiger_fulb_alertleft_-090lt_nowep",
            "walkcycle_+000fw": "tiger_fulb_walkcycle_+000fw_nowep",
            "walkcyclefast_+000fw": "tiger_fulb_walkcycle_+000fw_nowep",
            "walkturn_+090rt": "tiger_fulb_walkturn_+090rt_nowep",
            "walkturn_-090lt": "tiger_fulb_walkturn_-090lt_nowep",
            "walkturnfast_+090rt": "tiger_fulb_walkturn_+090rt_nowep",
            "walkturnfast_-090lt": "tiger_fulb_walkturn_-090lt_nowep",
            "runcycle_+000fw": "tiger_fulb_runcycle_+000fw_nowep",
            "runturn_+090rt": "tiger_fulb_runturn_+090rt_nowep",
            "runturn_-090lt": "tiger_fulb_runturn_-090lt_nowep",
        },
        "actions": {"pounce": ("tiger_fulb_pounce_success_+000fw_nowep", "runcycle_+000fw"),
                    "die": ("tiger_fulb_die_+000fw_nowep", "runcycle_+000fw")},
        "death_ragdoll": 3,
        "archetype": "Animals/DLC/Lion.xml",
    },
    "crocodile": {
        "folder": r"graphics\characters\animals\crocodile",
        "rig": FC3 / "__fc3_graphics/_common/characters/animals/crocodile/hips_ref.skeleton",
        "ragdoll": FC3 / "__fc3_graphics/_common/characters/animals/crocodile/crocodile_ragdoll.hkx",
        "mesh": FC3 / "__fc3_graphics/_common/characters/animals/crocodile/crocodile.xbg",
        "textures": FC3 / "__fc3_graphics/_common/_textures/characters/animals/crocodile",
        "texture_names": {"crocodile_d": "crocodile_d", "crocodile_n": "crocodile_n", "crocodile_m": "crocodile_m"},
        "materials": {
            "crocodile_skin": ("CROCODILE_SKIN", GOAT_FUR, {"SkinTexture": "crocodile_d", "NormalTexture1": "crocodile_n",
                                                            "MaskTexture1": "crocodile_m"},
                               SKIN_TINT),
        },
        "mesh_materials": ["crocodile_skin", "crocodile_skin"],
        # Its alert hisses, played as it warns, and its long roars for its death.
        "voice": {
            "sndAlertSound": ("001a3f4e", None, ZEBRA_ALERT),
            "sndDeathSound": ("001a3f4b", None, ZEBRA_DEATH),
        },
        "clips": FC3 / "characters/_common/animations/animals/crocodile",
        "species": 11,
        # It has no plain idle, grazing or turns: it lies aware, raises itself alert, and walks, jogs and turns
        # on its cycles.
        "clip_map": {
            "idle_+000fw": "croc_fulb_awarecycle_+000fw_nowep",
            "eat_+000fw": "croc_fulb_awarecycle_+000fw_nowep",
            "eat_+180bk": "croc_fulb_awarecycle_+000fw_nowep",
            "headtwitch_+000fw": "croc_fulb_awarecycle_+000fw_nowep",
            "lookat_+000fw": "croc_fulb_alertcycle_+000fw_nowep",
            "lookat_+090rt": "croc_fulb_alertcycle_+000fw_nowep",
            "lookat_-090lt": "croc_fulb_alertcycle_+000fw_nowep",
            "walkcycle_+000fw": "croc_fulb_walkcycle_+000fw_nowep",
            "walkcyclefast_+000fw": "croc_fulb_jogcycle_+000fw_nowep",
            "walkturn_+090rt": "croc_fulb_walkcycle_+000fw_nowep",
            "walkturn_-090lt": "croc_fulb_walkcycle_+000fw_nowep",
            "walkturnfast_+090rt": "croc_fulb_jogcycle_+000fw_nowep",
            "walkturnfast_-090lt": "croc_fulb_jogcycle_+000fw_nowep",
            "runcycle_+000fw": "croc_fulb_jogcycle_+000fw_nowep",
            "runturn_+090rt": "croc_fulb_jogcycle_+000fw_nowep",
            "runturn_-090lt": "croc_fulb_jogcycle_+000fw_nowep",
        },
        # The lunge of its goat kill, its only forward attack.
        "actions": {"bite": ("croc_fulb_crockillgoat_+000fw_nowep", "runcycle_+000fw"),
                    "die": ("croc_fulb_die_+000fw_nowep", "runcycle_+000fw")},
        "death_ragdoll": 3,
        "archetype": "Animals/DLC/Crocodile.xml",
    },
    "leopard": {
        "folder": r"graphics\characters\animals\leopard",
        "rig": FC3 / "__fc3_graphics/_common/characters/animals/leopard/pelvis_ref.skeleton",
        "ragdoll": FC3 / "__fc3_graphics/_common/characters/animals/leopard/leopard_ragdoll.hkx",
        "mesh": FC3 / "__fc3_graphics/_common/characters/animals/leopard/leopard_01.xbg",
        "textures": FC3 / "__fc3_graphics/_common/_textures/characters/animals/leopard",
        # The leopard has a specular map where the dog had a mask; a flat mask of the goat's typical value stands in.
        "texture_names": {"leopard_d": "leopard_v2_01_d", "leopard_n": "leopard_v2_01_n",
                          "leopard_m": ("flat", (255, 155, 255)), "leopard_eye_d": "leopard_eye_d"},
        "materials": {
            "leopard_fur": ("LEOPARD_FUR", GOAT_FUR, {"SkinTexture": "leopard_d", "NormalTexture1": "leopard_n",
                                                      "MaskTexture1": "leopard_m"},
                            SKIN_TINT),
            "leopard_eye": ("LEOPARD_EYE", GOAT_EYE, {"DiffuseTexture1": "leopard_eye_d"}, {}),
        },
        # Its first slot draws the eyes and its second the body.
        "mesh_materials": ["leopard_eye", "leopard_fur"],
        # Its pounce roars as it growls, and its close-attack snarls for its death.
        "voice": {
            "sndAlertSound": ("001a400a", None, ZEBRA_ALERT),
            "sndDeathSound": ("001a400e", None, ZEBRA_DEATH),
        },
        "clips": FC3 / "characters/_common/animations/animals/leopard",
        "species": 12,
        "clip_map": {
            "idle_+000fw": "leopard_fulb_idlecycle_+000fw_nowep",
            "eat_+000fw": "leopard_fulb_eat_stp_+000fw_nowep",
            "eat_+180bk": "leopard_fulb_eat_stp_+000fw_nowep",
            "headtwitch_+000fw": "leopard_fulb_cleanfur_stp",
            "lookat_+000fw": "leopard_fulb_alert_+000fw_nowep",
            "lookat_+090rt": "leopard_fulb_alert_+090rt_nowep",
            "lookat_-090lt": "leopard_fulb_alert_-090lt_nowep",
            "walkcycle_+000fw": "leopard_fulb_walkcycle_+000fw_nowep",
            "walkcyclefast_+000fw": "leopard_fulb_sneakcycle_+000fw_nowep",
            "walkturn_+090rt": "leopard_fulb_walkturn_+090rt_nowep",
            "walkturn_-090lt": "leopard_fulb_walkturn_-090lt_nowep",
            "walkturnfast_+090rt": "leopard_fulb_sneakturn_+090rt_nowep",
            "walkturnfast_-090lt": "leopard_fulb_sneakturn_-090lt_nowep",
            "runcycle_+000fw": "leopard_fulb_runcycle_+000fw_nowep",
            "runturn_+090rt": "leopard_fulb_runturn_+090rt_nowep",
            "runturn_-090lt": "leopard_fulb_runturn_-090lt_nowep",
        },
        "actions": {"pounce": ("leopard_fulb_attack_success_+000fw_nowep", "runcycle_+000fw"),
                    "die": ("leopard_fulb_die_+000fw_nowep", "runcycle_+000fw")},
        "death_ragdoll": 3,
        "archetype": "Animals/DLC/Leopard.xml",
    },
    # A bushpig: Far Cry 3's boar as it is.
    "bushpig": {
        "folder": r"graphics\characters\animals\bushpig",
        "rig": FC3 / "__fc3_graphics/_common/characters/animals/boar/hips_ref.skeleton",
        "ragdoll": FC3 / "__fc3_graphics/_common/characters/animals/boar/boar_ragdoll.hkx",
        "mesh": FC3 / "__fc3_graphics/_common/characters/animals/boar/boar.xbg",
        "textures": FC3 / "__fc3_graphics/_common/_textures/characters/animals/boar",
        "texture_names": {"bushpig_d": "boar_d", "bushpig_n": "boar_n", "bushpig_m": "boar_m",
                          "bushpig_eye_d": "boar_eye_d"},
        "materials": {
            "bushpig_skin": ("BUSHPIG_SKIN", GOAT_FUR, {"SkinTexture": "bushpig_d", "NormalTexture1": "bushpig_n",
                                                        "MaskTexture1": "bushpig_m"},
                             SKIN_TINT),
            "bushpig_eye": ("BUSHPIG_EYE", GOAT_EYE, {"DiffuseTexture1": "bushpig_eye_d"}, {}),
        },
        # Its first slot draws the body and its second, named Boar_Main_Body, the eyes.
        "mesh_materials": ["bushpig_skin", "bushpig_eye"],
        # Its alert grunts, and its butt's grunts for its death: its death clip has only a bank shared by many animals.
        "voice": {
            "sndAlertSound": ("000a4770", None, ZEBRA_ALERT),
            "sndDeathSound": ("000a4768", None, ZEBRA_DEATH),
        },
        "clips": FC3 / "characters/_common/animations/animals/boar",
        "species": 13,
        "clip_map": {
            "idle_+000fw": "boar_fulb_idlecycle_+000fw_nowep",
            "eat_+000fw": "boar_fulb_eat_+000fw_nowep",
            "eat_+180bk": "boar_fulb_eat_+180bk_nowep",
            "headtwitch_+000fw": "boar_fulb_sniff_+000fw_nowep",
            "lookat_+000fw": "boar_fulb_alert_+000fw_nowep",
            "lookat_+090rt": "boar_fulb_alert_+090rt_nowep",
            "lookat_-090lt": "boar_fulb_alert_-090lt_nowep",
            "walkcycle_+000fw": "boar_fulb_walkcycle_+000fw_nowep",
            "walkcyclefast_+000fw": "boar_fulb_jogcycle_+000fw_nowep",
            "walkturn_+090rt": "boar_fulb_walkturn_+090rt_nowep",
            "walkturn_-090lt": "boar_fulb_walkturn_-090lt_nowep",
            "walkturnfast_+090rt": "boar_fulb_jogcycleturn_+090rt_nowep",
            "walkturnfast_-090lt": "boar_fulb_jogcycleturn_-090lt_nowep",
            "runcycle_+000fw": "boar_fulb_runcycle_+000fw_nowep",
            "runturn_+090rt": "boar_fulb_runcycleturn_+090rt_nowep",
            "runturn_-090lt": "boar_fulb_runcycleturn_-090lt_nowep",
        },
        # It dies into its ragdoll as retail animals do: under control 3 its death clip never plays and it stands frozen.
        "actions": {"butt": ("boar_fulb_closeattackbutt_+000fw_nowep", "runcycle_+000fw")},
        "archetype": "Animals/DLC/Bushpig.xml",
    },
    # A village dog: Far Cry 3's pitbull as it is, in its beige coat.
    "dog": {
        "folder": r"graphics\characters\animals\dog",
        "rig": FC3 / "__fc3_graphics/_common/characters/animals/dog_pitbull/hips_ref.skeleton",
        "ragdoll": FC3 / "__fc3_graphics/_common/characters/animals/dog_pitbull/dog_pitbull.hkx",
        "mesh": FC3 / "__fc3_graphics/_common/characters/animals/dog_pitbull/dog_pitbull.xbg",
        "textures": FC3 / "__fc3_graphics/_common/_textures/characters/animals/dogpitbull",
        # Its map beside the diffuse is specular; a flat mask of the goat's typical value stands in, as for the leopard.
        "texture_names": {"dog_d": "dog_d_beige", "dog_n": "dog_n", "dog_m": ("flat", (255, 155, 255)),
                          "dog_collar_d": "collar_d", "dog_collar_n": "collar_n"},
        "materials": {
            "dog_fur": ("DOG_FUR", GOAT_FUR, {"SkinTexture": "dog_d", "NormalTexture1": "dog_n", "MaskTexture1": "dog_m"},
                        SKIN_TINT),
            "dog_collar": ("DOG_COLLAR", GOAT_FUR, {"SkinTexture": "dog_collar_d", "NormalTexture1": "dog_collar_n",
                                                    "MaskTexture1": "dog_m"},
                           SKIN_TINT),
        },
        # Its slots draw the eyes and mouth, painted on the coat's texture, the collar, and the body.
        "mesh_materials": ["dog_fur", "dog_collar", "dog_fur"],
        # Its double barks, and the rabid dog's yelps for its death: its own death clips carry only a shared bank.
        "voice": {
            "sndAlertSound": ("0013dfd8", None, ZEBRA_ALERT),
            "sndDeathSound": ("001ae4c1", "0x001ae4bf", ZEBRA_DEATH),
        },
        "clips": FC3 / "characters/_common/animations/animals/pitbull",
        "species": 14,
        "clip_map": {
            "idle_+000fw": "dog_fulb_idle_+000fw_nowep_i1",
            "eat_+000fw": "dog_fulb_idle_digeatmud_+000fw_nowep_i1",
            "eat_+180bk": "dog_fulb_idle_sniff_+090rt_nowep_i1",
            "headtwitch_+000fw": "dog_fulb_idle_scratchleft_+000fw_nowep_i1",
            "lookat_+000fw": "dog_fulb_lookat_+000fw",
            "lookat_+090rt": "dog_fulb_idle_sniff_+090rt_nowep_i1",
            "lookat_-090lt": "dog_fulb_idle_sniff_-090lt_nowep_i1",
            "walkcycle_+000fw": "dog_fulb_walkrelaxcycle_+000fw_nowep_i1",
            "walkcyclefast_+000fw": "dog_fulb_runcycle_+000fw_nowep_i1",
            "walkturn_+090rt": "dog_fulb_walkrelaxcycleturn_+090rt_nowep_i1",
            "walkturn_-090lt": "dog_fulb_walkrelaxcycleturn_-090lt_nowep_i1",
            "walkturnfast_+090rt": "dog_fulb_runcycleturn_+090rt_nowep_i1",
            "walkturnfast_-090lt": "dog_fulb_runcycleturn_-090lt_nowep_i1",
            "runcycle_+000fw": "dog_fulb_sprintcycle_+000fw_nowep_i1",
            "runturn_+090rt": "dog_fulb_sprintcycleturn_+090rt_nowep_i1",
            "runturn_-090lt": "dog_fulb_sprintcycleturn_-090lt_nowep_i1",
        },
        "actions": {"bark": ("dog_fulb_idleattack_bark_+000fw_nowep_i1", "runcycle_+000fw"),
                    "die": ("dog_fulb_diefromrun_bulletfront_+000fw_nowep", "runcycle_+000fw")},
        "death_ragdoll": 3,
        "archetype": "Animals/DLC/VillageDog.xml",
    },
    # A baboon: Far Cry 3's macaque as it is, until its reskin.
    "baboon": {
        "folder": r"graphics\characters\animals\baboon",
        "rig": FC3 / "__fc3_graphics/_common/characters/animals/macaque/hips_ref.skeleton",
        "ragdoll": FC3 / "__fc3_graphics/_common/characters/animals/macaque/macaque_ragdoll.hkx",
        "mesh": FC3 / "__fc3_graphics/_common/characters/animals/macaque/macaque.xbg",
        "textures": FC3 / "__fc3_graphics/_common/_textures/characters/animals/macaque",
        "texture_names": {"baboon_d": "macaque_d", "baboon_n": "macaque_n", "baboon_m": ("flat", (255, 155, 255)),
                          "baboon_fur_d": ("fur", "macaque_fur_d", (66, 56, 45))},
        "materials": {
            "baboon_skin": ("BABOON_SKIN", GOAT_FUR, {"SkinTexture": "baboon_d", "NormalTexture1": "baboon_n",
                                                      "MaskTexture1": "baboon_m"},
                            SKIN_TINT),
            # Fur cards over the body, alpha-tested by Generic, as the lion's are.
            "baboon_fur": ("BABOON_FUR", BIRD, {"DiffuseTexture1": "baboon_fur_d"},
                           FUR_CARD),
        },
        # Its first slot draws the fur cards and its second, named Macaque_Fur, the body.
        "mesh_materials": ["baboon_fur", "baboon_skin"],
        # Its alarm calls, and its chatter for its death: its death clip carries only a shared bank.
        "voice": {
            "sndAlertSound": ("001a4195", None, ZEBRA_ALERT),
            "sndDeathSound": ("001aa483", None, ZEBRA_DEATH),
        },
        "clips": FC3 / "characters/_common/animations/animals/macaque",
        "species": 15,
        "clip_map": {
            "idle_+000fw": "monkey_fulb_idle01_+000fw_nowep",
            "eat_+000fw": "monkey_fulb_sit01_+000fw_nowep",
            "eat_+180bk": "monkey_fulb_sit02_+000fw_nowep",
            "headtwitch_+000fw": "monkey_fulb_tickle_stp",
            "lookat_+000fw": "monkey_fulb_aware_+000fw_nowep",
            "lookat_+090rt": "monkey_fulb_aware_+000fw_nowep",
            "lookat_-090lt": "monkey_fulb_aware_+000fw_nowep",
            "walkcycle_+000fw": "monkey_fulb_walkcycle_+000fw_nowep",
            "walkcyclefast_+000fw": "monkey_fulb_jogcycle_+000fw_nowep",
            "walkturn_+090rt": "monkey_fulb_walkturn_+090rt_nowep",
            "walkturn_-090lt": "monkey_fulb_walkturn_-090lt_nowep",
            "walkturnfast_+090rt": "monkey_fulb_jogturn_+090rt_nowep",
            "walkturnfast_-090lt": "monkey_fulb_jogturn_-090lt_nowep",
            "runcycle_+000fw": "monkey_fulb_runcycle_+000fw_nowep",
            "runturn_+090rt": "monkey_fulb_runturn_+090rt_nowep",
            "runturn_-090lt": "monkey_fulb_runturn_-090lt_nowep",
        },
        # The macaque has no attack: its bite is its alarm rearing.
        "actions": {"bite": ("monkey_fulb_aware_+000fw_nowep", "runcycle_+000fw"),
                    "die": ("monkey_fulb_die_+000fw_nowep", "runcycle_+000fw")},
        "death_ragdoll": 3,
        "archetype": "Animals/DLC/Baboon.xml",
    },
    # A tortoise: Far Cry 3's giant tortoise as it is. It pulls into its shell when a player comes close; and should it
    # ever run, its run is its shrinking loop, which goes nowhere.
    "tortoise": {
        "folder": r"graphics\characters\animals\tortoise",
        "rig": FC3 / "__fc3_graphics/_common/characters/animals/gtortoise/pelvis_ref.skeleton",
        "ragdoll": FC3 / "__fc3_graphics/_common/characters/animals/gtortoise/gtortoise_ragdoll.hkx",
        "mesh": FC3 / "__fc3_graphics/_common/characters/animals/gtortoise/gtortoise.xbg",
        "textures": FC3 / "__fc3_graphics/_common/_textures/characters/animals/gtortoise",
        "texture_names": {"tortoise_d": "gtortoise_d", "tortoise_n": "gtortoise_n", "tortoise_m": ("flat", (255, 155, 255))},
        "materials": {
            "tortoise_skin": ("TORTOISE_SKIN", GOAT_FUR, {"SkinTexture": "tortoise_d", "NormalTexture1": "tortoise_n",
                                                          "MaskTexture1": "tortoise_m"},
                              SKIN_TINT),
        },
        "mesh_materials": ["tortoise_skin"],
        # Its hurt hiss as it hides, and its death's.
        "voice": {
            "sndAlertSound": ("001ae391", None, ZEBRA_ALERT),
            "sndDeathSound": ("001ae389", None, ZEBRA_DEATH),
        },
        "clips": FC3 / "characters/_common/animations/animals/gtortoise",
        "species": 16,
        "clip_map": {
            "idle_+000fw": "gtortoise_fulb_idle_+000fw_nowep",
            "eat_+000fw": "gtortoise_fulb_eat_stp",
            "eat_+180bk": "gtortoise_fulb_eat_stp",
            "headtwitch_+000fw": "gtortoise_lookaround_stp",
            "lookat_+000fw": "gtortoise_fulb_awarecycle_+000fw_nowep",
            "lookat_+090rt": "gtortoise_fulb_awarecycle_+000fw_nowep",
            "lookat_-090lt": "gtortoise_fulb_awarecycle_+000fw_nowep",
            "walkcycle_+000fw": "gtortoise_fulb_walkcycle_+000fw_nowep",
            "walkcyclefast_+000fw": "gtortoise_fulb_walkcycle_+000fw_nowep",
            "walkturn_+090rt": "gtortoise_fulb_walkturn_+090rt_nowep",
            "walkturn_-090lt": "gtortoise_fulb_walkturn_-090lt_nowep",
            "walkturnfast_+090rt": "gtortoise_fulb_walkturn_+090rt_nowep",
            "walkturnfast_-090lt": "gtortoise_fulb_walkturn_-090lt_nowep",
            "runcycle_+000fw": "gtortoise_fulb_hurtshrinkcycle_+000fw_nowep",
            "runturn_+090rt": "gtortoise_fulb_hurtshrinkcycle_+000fw_nowep",
            "runturn_-090lt": "gtortoise_fulb_hurtshrinkcycle_+000fw_nowep",
        },
        "actions": {"hide": ("gtortoise_fulb_hurtshrinkcycle_+000fw_nowep", "runcycle_+000fw"),
                    "die": ("gtortoise_fulb_die_+000fw_nowep", "runcycle_+000fw")},
        "death_ragdoll": 3,
        "archetype": "Animals/DLC/Tortoise.xml",
    },
    # A river crab: Far Cry 3's crab as it is, on the retail animal brain, silent.
    "crab": {
        "folder": r"graphics\characters\animals\crab",
        "rig": FC3 / "__fc3_graphics/_common/characters/animals/crab/pelvis_ref.skeleton",
        "ragdoll": FC3 / "__fc3_graphics/_common/characters/animals/crab/crab_ragdoll.hkx",
        "mesh": FC3 / "__fc3_graphics/_common/characters/animals/crab/crab.xbg",
        "textures": FC3 / "__fc3_graphics/_common/_textures/characters/animals/crab",
        # Far Cry 3 gives it a diffuse alone: a flat normal, as Far Cry 2 stores one, and a flat mask stand in.
        "texture_names": {"crab_d": "crab_d", "crab_n": ("flat", (128, 128, 128, 128)),
                          "crab_m": ("flat", (255, 155, 255))},
        "materials": {
            "crab_shell": ("CRAB_SHELL", GOAT_FUR, {"SkinTexture": "crab_d", "NormalTexture1": "crab_n",
                                                    "MaskTexture1": "crab_m"},
                           SKIN_TINT),
        },
        "mesh_materials": ["crab_shell"],
        "clips": FC3 / "characters/_common/animations/animals/crab",
        "species": 17,
        "clip_map": {
            "idle_+000fw": "crab_fulb_idlecycle_+000fw_nowep",
            "eat_+000fw": "crab_fulb_idlecycle_+000fw_nowep",
            "eat_+180bk": "crab_fulb_idlecycle_+000fw_nowep",
            "headtwitch_+000fw": "crab_fulb_idlecycle_+000fw_nowep",
            "lookat_+000fw": "crab_fulb_idlecycle_+000fw_nowep",
            "lookat_+090rt": "crab_fulb_idlecycle_+000fw_nowep",
            "lookat_-090lt": "crab_fulb_idlecycle_+000fw_nowep",
            "walkcycle_+000fw": "crab_fulb_walkfwcycle_+000fw_nowep",
            "walkcyclefast_+000fw": "crab_fulb_walkfwcycle_+000fw_nowep",
            "walkturn_+090rt": "crab_fulb_walkfwturn_+090rt_nowep",
            "walkturn_-090lt": "crab_fulb_walkfwturn_-090t_nowep",
            "walkturnfast_+090rt": "crab_fulb_walkfwturn_+090rt_nowep",
            "walkturnfast_-090lt": "crab_fulb_walkfwturn_-090t_nowep",
            "runcycle_+000fw": "crab_fulb_walkfwcycle_+000fw_nowep",
            "runturn_+090rt": "crab_fulb_walkfwturn_+090rt_nowep",
            "runturn_-090lt": "crab_fulb_walkfwturn_-090t_nowep",
        },
        "actions": {"die": ("crab_fulb_die_+000fw_nowep", "runcycle_+000fw")},
        "death_ragdoll": 3,
        "archetype": "Animals/DLC/Crab.xml",
    },
    # A vulture on the ground at a kill: Far Cry 3's vulture on the retail animal brain. Frightened, it flaps off low,
    # its run its hovering flap; it cannot leave the ground.
    "vulture": {
        "folder": r"graphics\characters\animals\vulture",
        "rig": FC3 / "__fc3_graphics/_common/characters/animals/vulture/hips_ref.skeleton",
        "ragdoll": FC3 / "__fc3_graphics/_common/characters/animals/vulture/vulture_ragdoll.hkx",
        "mesh": FC3 / "__fc3_graphics/_common/characters/animals/vulture/vulture.xbg",
        "textures": FC3 / "__fc3_graphics/_common/_textures/characters/animals/vulture",
        "texture_names": {"vulture_d": "vulture_d", "vulture_n": "vulture_n", "vulture_m": "vulture_m"},
        "materials": {
            "vulture_feathers": ("VULTURE_FEATHERS", GOAT_FUR, {"SkinTexture": "vulture_d", "NormalTexture1": "vulture_n",
                                                                "MaskTexture1": "vulture_m"},
                                 SKIN_TINT),
        },
        "mesh_materials": ["vulture_feathers"],
        # Its calls, and its death on the ground.
        "voice": {
            "sndAlertSound": ("0019586e", None, ZEBRA_ALERT),
            "sndDeathSound": ("001ae36b", None, ZEBRA_DEATH),
        },
        "clips": FC3 / "characters/_common/animations/animals/vulture",
        "species": 18,
        "clip_map": {
            "idle_+000fw": "vulture_fulb_idle01_+000fw_nowep",
            "eat_+000fw": "vulture_fulb_eat_+000fw_nowep",
            "eat_+180bk": "vulture_fulb_eat_+000fw_nowep",
            "headtwitch_+000fw": "vulture_fulb_flapwings_stp",
            "lookat_+000fw": "vulture_fulb_idle02_+000fw_nowep",
            "lookat_+090rt": "vulture_fulb_idle02_+000fw_nowep",
            "lookat_-090lt": "vulture_fulb_idle02_+000fw_nowep",
            "walkcycle_+000fw": "vulture_fulb_walkcycle_+000fw_nowep",
            "walkcyclefast_+000fw": "vulture_fulb_walkcycle_+000fw_nowep",
            "walkturn_+090rt": "vulture_fulb_walkturn_+090rt_nowep",
            "walkturn_-090lt": "vulture_fulb_walkturn_-090lt_nowep",
            "walkturnfast_+090rt": "vulture_fulb_walkturn_+090rt_nowep",
            "walkturnfast_-090lt": "vulture_fulb_walkturn_-090lt_nowep",
            "runcycle_+000fw": "vulture_fulb_hover_+000fw_nowep",
            "runturn_+090rt": "vulture_fulb_hoverturn_+090rt_nowep",
            "runturn_-090lt": "vulture_fulb_hoverturn_-090lt_nowep",
        },
        "actions": {"die": ("vulture_fulb_die02_ground_+000fw_nowep", "runcycle_+000fw")},
        "death_ragdoll": 3,
        "archetype": "Animals/DLC/Vulture.xml",
    },
}

# The birds' flock, whose archetype a new flock copies.
BIRDS_LIBRARY = MAIN / "tmp/derived/world1-entitylibrary/entitylibrary.xml"

# Flocks: a Far Cry 3 rig and clip with meshes, no MOVE, ragdoll or brain, in a copy of the birds' archetype.
FLOCKS = {
    "fish": {
        "folder": r"graphics\characters\animals\fish",
        "rig": FC3 / "__fc3_graphics/_common/characters/animals/fish/spine_ref.skeleton",
        "clip": FC3 / "characters/_common/animations/animals/fish/fish_fulb_swim_+000fw_nowep.mab",
        "textures": FC3 / "__fc3_graphics/_common/_textures/characters/animals/fish",
        # Each subgroup: (Far Cry 3 mesh, its diffuse and normal textures, units). river_fish01 has no textures.
        "subgroups": [
            ("river_fish02", "river_fish02_d", "river_fish02_n", 5),
            ("river_fish03", "river_fish03_d", "river_fish03_n", 4),
            ("river_fish_04", "river_fish_04_d", "river_fish_04_n", 5),
        ],
        "archetype": "Animals/DLC/FishShoal.xml",
        "name": "DLC.FishShoal",
        "entity_id": 5745,
        # The birds' values changed for small fish under water (docs/docs/design/attacking-animals.md, Fish shoals).
        "values": {"fZoneHeight": "1.5", "fZoneRadius": "6", "fForwardSpeed": "1.5", "fPitchSoftMax": "6",
                   "iNbWanderers": "4", "fBankingAmount": "0.2", "fSphereDistance": "2", "fSphereRadius": "1.5",
                   "fSeparationRadius": "1.5", "fAlignmentRadius": "2.5", "fCohesionRadius": "3.5"},
    },
    # Crows flapping about over settlements, two subgroups so they do not all beat in step.
    "crows": {
        "folder": r"graphics\characters\animals\crow",
        "rig": FC3 / "__fc3_graphics/_common/characters/animals/bird_crow/hips_ref.skeleton",
        "clip": FC3 / "characters/_common/animations/animals/bird_crow/crow_fulb_flyingcycle_new_+000fw_nowep.mab",
        "textures": FC3 / "__fc3_graphics/_common/_textures/characters/animals/bird_crow",
        "subgroups": [("bird_crow", "bird_crow_d", "bird_crow_n", 4), ("bird_crow", "bird_crow_d", "bird_crow_n", 4)],
        "archetype": "Animals/DLC/Crows.xml",
        "name": "DLC.Crows",
        "entity_id": 5756,
        "values": {"fZoneHeight": "6", "fZoneRadius": "35", "fForwardSpeed": "7", "iNbWanderers": "3", "fYawRandom": "200"},
    },
    # A black eagle soaring alone, high: few turns, so it rounds its wide zone's edge, banked.
    "eagle": {
        "folder": r"graphics\characters\animals\eagle",
        "rig": FC3 / "__fc3_graphics/_common/characters/animals/black_eagle/pelvis_ref.skeleton",
        "clip": FC3 / "characters/_common/animations/animals/black_eagle/beagle_fulb_hovercycle_+000fw_nowep.mab",
        "textures": FC3 / "__fc3_graphics/_common/_textures/characters/animals/black_eagle",
        "subgroups": [("black_eagle", "black_eagle_d", "black_eagle_n", 1)],
        "archetype": "Animals/DLC/Eagle.xml",
        "name": "DLC.Eagle",
        "entity_id": 5757,
        "values": {"fZoneHeight": "10", "fZoneRadius": "80", "fForwardSpeed": "10", "fPitchSoftMax": "4",
                   "iNbWanderers": "1", "fYawRandom": "15", "fBankingAmount": "0.8"},
    },
    # Vultures circling on a thermal, gliding, as the eagle soars but slower and closer.
    "vultures": {
        "folder": r"graphics\characters\animals\vulture",
        "rig": FC3 / "__fc3_graphics/_common/characters/animals/vulture/hips_ref.skeleton",
        "clip": FC3 / "characters/_common/animations/animals/vulture/vulture_fulb_hover_inair_+000fw_nowep.mab",
        "textures": FC3 / "__fc3_graphics/_common/_textures/characters/animals/vulture",
        "subgroups": [("vulture", "vulture_d", "vulture_n", 5)],
        "archetype": "Animals/DLC/Vultures.xml",
        "name": "DLC.Vultures",
        "entity_id": 5758,
        "values": {"fZoneHeight": "8", "fZoneRadius": "50", "fForwardSpeed": "7", "fPitchSoftMax": "4",
                   "iNbWanderers": "5", "fYawRandom": "20", "fBankingAmount": "0.9"},
    },
}


def cli(*args):
    run = subprocess.run([str(CLI), *map(str, args)], capture_output=True, text=True)
    if run.returncode != 0:
        sys.exit(f"jackall-cli {' '.join(map(str, args[:2]))} failed:\n{run.stdout}{run.stderr}")
    return run.stdout


def layer_path(game_path):
    return LAYER / game_path.replace("\\", "/")


def fc3_dds(path):
    data = path.read_bytes()
    return data[struct.unpack_from("<I", data, 8)[0]:]


def fc3_image(fc3_dir, name):
    """The top level of a Far Cry 3 texture as an image: a PC .xbt, or an untiled Xbox 360 .dds."""
    for stem in (f"{name}_mip0", name):
        if (fc3_dir / f"{stem}.dds").exists():
            return Image.open(fc3_dir / f"{stem}.dds")
        if (fc3_dir / f"{stem}.xbt").exists():
            return Image.open(io.BytesIO(fc3_dds(fc3_dir / f"{stem}.xbt")))
    raise SystemExit(f"no texture {name} in {fc3_dir}")


def baked_texture(fc3_dir, name, pattern, out):
    """A Far Cry 3 diffuse times the pattern its shader tints it by, which Far Cry 2's shaders cannot do,
    as a Far Cry 2 .xbt."""
    base = fc3_image(fc3_dir, name).convert("RGB")
    pattern = fc3_image(fc3_dir, pattern).convert("RGB").resize(base.size, Image.BILINEAR)
    encode(ImageChops.multiply(base, pattern), out)


def lioness(image):
    """The tiger's coat as a lioness's: each stripe, a pixel much darker than the fur around it, refilled from
    that fur with the grain mirrored across the stripe's edge, then the coat turned tawny."""
    rgb = np.asarray(image.convert("RGB"), np.float32) / 255
    keep = np.zeros(rgb.shape[:2], bool)
    for x0, y0, x1, y1 in TIGER_FEATURES:
        keep[y0:y1, x0:x1] = True
    lum = rgb @ LUMA
    background = surround(rgb, (lum >= 0.15).astype(np.float32))
    stripe = ((lum < 0.7 * (background @ LUMA)) | (lum < 0.15)) & ~keep
    stripe = ndimage.binary_dilation(stripe, iterations=2) & ~keep
    fill = surround(rgb, (~stripe).astype(np.float32))
    grain = rgb - ndimage.gaussian_filter(rgb, (2, 2, 0))
    _, (iy, ix) = ndimage.distance_transform_edt(stripe, return_indices=True)
    py, px = np.nonzero(stripe)
    qy, qx = iy[py, px], ix[py, px]
    my, mx = np.clip(2 * qy - py, 0, rgb.shape[0] - 1), np.clip(2 * qx - px, 0, rgb.shape[1] - 1)
    mirrored = ~stripe[my, mx]
    rgb[py, px] = fill[py, px] + grain[np.where(mirrored, my, qy), np.where(mirrored, mx, qx)]
    # Tawny all over: the tiger's white fur takes a third of the colour, its orange keeps most of it.
    hsv = np.asarray(Image.fromarray((np.clip(rgb, 0, 1) * 255).astype(np.uint8)).convert("HSV"), np.float32) / 255
    hsv[..., 0] = TAWNY_HUE / 255
    hsv[..., 2] *= 0.88 + 0.15 * hsv[..., 1]
    hsv[..., 1] = 0.32 + 0.6 * hsv[..., 1]
    return Image.fromarray((np.clip(hsv, 0, 1) * 255).astype(np.uint8), "HSV").convert("RGB")


def surround(rgb, weight):
    """Each pixel's mean colour of the weighted pixels around it, 6 px across, or 18 where few are near."""
    def mean(sigma):
        w = ndimage.gaussian_filter(weight, sigma)
        total = np.stack([ndimage.gaussian_filter(rgb[..., c] * weight, sigma) for c in range(3)], -1)
        return total / np.maximum(w, 1e-4)[..., None], w
    near, w = mean(6)
    return near if (w > 0.15).all() else np.where((w > 0.15)[..., None], near, mean(18)[0])


def fur_cards(image, rgb):
    """Grey fur strands coloured so their mean grey becomes the colour, their soft alpha cut hard at a quarter."""
    grey = np.asarray(image.convert("L"), np.float32)
    tinted = np.clip(grey[..., None] / grey.mean() * np.array(rgb, np.float32), 0, 255).astype(np.uint8)
    out = Image.fromarray(tinted, "RGB")
    out.putalpha(image.getchannel("A").point(lambda a: 255 if a >= 64 else 0))
    return out


def fc2_normal(image):
    """An Xbox 360 normal map, X in red and Y in green, as Far Cry 2's: Y in red, green and blue, X in alpha."""
    x, y, _, _ = image.convert("RGBA").split()
    return Image.merge("RGBA", (y, y, y, x))


def encode(image, out):
    """An image as a Far Cry 2 .xbt with its mip chain: DXT5 where its alpha holds anything, else DXT1."""
    out.parent.mkdir(parents=True, exist_ok=True)
    alpha = image.mode == "RGBA" and image.getchannel("A").getextrema()[0] < 255
    with tempfile.TemporaryDirectory() as scratch:
        png = Path(scratch) / f"{out.stem}.png"
        image.save(png)
        run = subprocess.run([TEXCONV, "-nologo", "-f", "BC3_UNORM" if alpha else "BC1_UNORM", "-m", "0", "-dx9",
                              "-y", "-o", scratch, png], capture_output=True, text=True)
        if run.returncode != 0:
            sys.exit(f"texconv failed:\n{run.stdout}{run.stderr}")
        cli("xbt", "build", png.with_suffix(".dds"), "-o", out)


def texture(fc3_dir, name, out):
    """Joins Far Cry 3's split texture, the top level in <name>_mip0.xbt and the rest in <name>.xbt,
    into one DDS and wraps it as a Far Cry 2 .xbt. An untiled Xbox 360 texture, its top level alone,
    is encoded again with its mips."""
    if (fc3_dir / f"{name}.dds").exists():
        encode(fc3_image(fc3_dir, name), out)
        return
    rest = fc3_dds(fc3_dir / f"{name}.xbt")
    top_file = fc3_dir / f"{name}_mip0.xbt"
    if top_file.exists():
        top = fc3_dds(top_file)
        header = bytearray(top[:128])
        mips = struct.unpack_from("<I", rest, 28)[0] + 1
        struct.pack_into("<I", header, 8, struct.unpack_from("<I", header, 8)[0] | 0x20000)
        struct.pack_into("<I", header, 28, mips)
        struct.pack_into("<I", header, 108, struct.unpack_from("<I", header, 108)[0] | 0x400008)
        body = top[128:] + rest[128:]
    else:
        header, body = bytearray(rest[:128]), rest[128:]
    # NVIDIA Texture Tools stamps its name in the reserved words and marks a normal map with a
    # pixel-format flag and a swizzle code in the bit count. Far Cry 2's own headers carry neither,
    # and the swizzle is already Far Cry 2's: X in alpha, Y in green.
    header[32:76] = bytes(44)
    struct.pack_into("<II", header, 80, 0x4, struct.unpack_from("<I", header, 84)[0])
    struct.pack_into("<I", header, 88, 0)
    whole = bytes(header) + body
    out.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as scratch:
        dds_path = Path(scratch) / f"{name}.dds"
        dds_path.write_bytes(whole)
        cli("xbt", "build", dds_path, "-o", out)


def material(folder, file, name, template, slots, values):
    """A copy of a Far Cry 2 material with its textures, each named by file in the animal's folder, and values set."""
    out = layer_path(f"{folder}\\{file}.xbm")
    out.parent.mkdir(parents=True, exist_ok=True)
    cli("xbm", "new", out, "--name", name, "--from", template)
    cli("xbm", "set", out, *[f"{key}={folder}\\{tex}.xbt" for key, tex in slots.items()],
        *[f"{key}={value}" for key, value in values.items()], "-g", GAME)
    return f"{folder}\\{file}.xbm"


def chunk(b, tag):
    """Where the payload of a Far Cry 2 mesh's top-level chunk starts."""
    at = 32
    while at + 20 <= len(b):
        size, payload = struct.unpack_from("<II", b, at + 8)
        if b[at:at + 4][::-1] == tag:
            return at + size - payload
        at += size
    raise SystemExit(f"the mesh has no {tag.decode()} chunk")


def nodes(b):
    """(name, parent, rotation xyzw, translation) of every node of a Far Cry 2 mesh."""
    p = chunk(b, b"NODE")
    out = []
    q = p + 4
    for _ in range(struct.unpack_from("<I", b, p)[0]):
        parent = struct.unpack_from("<I", b, q + 12)[0]
        rot = struct.unpack_from("<4f", b, q + 16)
        pos = struct.unpack_from("<3f", b, q + 32)
        n = struct.unpack_from("<I", b, q + 0x44)[0]
        out.append((b[q + 0x48:q + 0x48 + n].decode(), None if parent == 0xFFFFFFFF else parent, rot, pos))
        q += 0x44 + 4 + n + 1
    return out


def descriptor(game_path, xbg):
    """The archetype's hidDescriptor: the mesh, its bounds and its node tree, as Far Cry 2 writes it."""
    b = xbg.read_bytes()
    tree = nodes(b)
    box = struct.unpack_from("<6f", b, chunk(b, b"BBOX"))
    lo, hi = box[:3], box[3:]

    def num(v):
        return f"{v:g}"

    def bone(index, depth):
        name, _, (x, y, z, w), pos = tree[index]
        kids = [i for i, node in enumerate(tree) if node[1] == index]
        pad = "  " * depth
        head = f'{pad}<bone name="{name}" pos="{",".join(map(num, pos))}" rot="{num(w)},{num(x)},{num(y)},{num(z)}"'
        if not kids:
            return [head + " />"]
        return [head + ">"] + [line for k in kids for line in bone(k, depth + 1)] + [f"{pad}</bone>"]

    root = next(i for i, node in enumerate(tree) if node[1] is None)
    lines = [
        "<hidDescriptor>",
        '  <component class="GraphicComponent" version="2" detail="0">',
        f'    <resource fileName="{game_path}" bboxMin="{",".join(map(num, lo))}" bboxMax="{",".join(map(num, hi))}" />',
        f'    <skeleton name="{tree[root][0]}" pos="0,0,0" rot="1,-0,-0,-0">',
        *[line for k in (i for i, node in enumerate(tree) if node[1] == root) for line in bone(k, 3)],
        "    </skeleton>",
        "  </component>",
        "</hidDescriptor>",
    ]
    return lines


def set_value(text, name, value):
    pattern = rf'(<value name="{re.escape(name)}" type="[^"]+">)[^<]*(</value>)'
    new, count = re.subn(pattern, lambda m: m.group(1) + value + m.group(2), text, count=1)
    if count != 1:
        raise SystemExit(f"no field {name}")
    return new


def archetype(path, species, files, hid_descriptor, sounds):
    """Points the archetype's hashed path fields, each beside its text_ twin, at the animal's files, and its sound
    fields at the animal's banks, played as the zebra's are, with sound type 0."""
    text = path.read_text(encoding="utf-8")
    for field, game_path in files.items():
        text = set_value(text, f"text_{field}", game_path)
        text = set_value(text, field, f"{path_id(game_path):08X}")
    text = set_value(text, "fileRagdoll", files["hidResourceId"])
    for field, event in sounds.items():
        text = set_value(text, field, f"0x{event:08X}")
        text = set_value(text, f"sndtp{field[3:]}Type", "0")
    # CAnimal's species is the first selAnimalSpecies in the file; the agent's comes later.
    text = re.sub(r'(<value name="selAnimalSpecies" type="UInt32">)\d+(</value>)',
                  lambda m: m.group(1) + str(species) + m.group(2), text, count=1)
    start = text.index("<hidDescriptor>")
    end = text.index("</hidDescriptor>") + len("</hidDescriptor>")
    indent = text[text.rindex("\n", 0, start) + 1:start]
    text = text[:start] + ("\n" + indent).join(hid_descriptor) + text[end:]
    path.write_bytes(text.encode("utf-8"))


def build(name, sounds):
    spec = ANIMALS[name]
    folder = spec["folder"]
    rig_path = f"{folder}\\{name}_ref.skeleton"
    mesh_path = f"{folder}\\{name}.xbg"
    ragdoll_path = f"{folder}\\{name}_ragdoll.hkx"

    cli("skeleton", "from-fc3", spec["rig"], "-o", layer_path(rig_path))
    cli("hkx", "from-fc3", spec["ragdoll"], "--template", GOAT_RAGDOLL, "-o", layer_path(ragdoll_path))

    for texture_name, source in spec["texture_names"].items():
        out = layer_path(f"{folder}\\{texture_name}.xbt")
        if isinstance(source, str):
            texture(spec["textures"], source, out)
        elif source[0] == "multiply":
            baked_texture(spec["textures"], source[1], source[2], out)
        elif source[0] == "normal":
            encode(fc2_normal(fc3_image(spec["textures"], source[1])), out)
        elif source[0] == "lioness":
            encode(lioness(fc3_image(spec["textures"], source[1])), out)
        elif source[0] == "fur":
            encode(fur_cards(fc3_image(spec["textures"], source[1]), source[2]), out)
        else:
            encode(Image.new("RGBA" if len(source[1]) == 4 else "RGB", (64, 64), source[1]), out)
    for file, (title, template, slots, values) in spec["materials"].items():
        material(folder, file, title, template, slots, values)
    materials = [f"{folder}\\{file}.xbm" for file in spec["mesh_materials"]]
    xbg = layer_path(mesh_path)
    cli("xbg", "from-fc3", spec["mesh"], "-o", xbg, *[arg for m in materials for arg in ("--material", m)])

    clips = animal_clips(name) + action_clips(name)
    for _, game_path, fc3_clip in clips:
        cli("mab", "from-fc3", spec["clips"] / f"{fc3_clip}.mab", "-o", layer_path(game_path))

    files = {"fileName": f"{folder}\\{name}.xml", "objModel": mesh_path, "fileSkeleton": rig_path,
             "hidResourceId": ragdoll_path}
    hid_descriptor = descriptor(mesh_path, xbg)
    for world in WORLDS:
        archetype(LAYER / f"worlds/{world}/generated/entitylibrary.fcb/{spec['archetype']}", spec["species"], files,
                  hid_descriptor, sounds)
    print(f"{name}: built")


def build_flock(name):
    spec = FLOCKS[name]
    folder = spec["folder"]
    rig_path = f"{folder}\\{name}_ref.skeleton"
    clip_path = f"{folder}\\animations\\{Path(spec['clip']).stem.removesuffix('_nowep')}.mab"
    cli("skeleton", "from-fc3", spec["rig"], "-o", layer_path(rig_path))
    cli("mab", "from-fc3", spec["clip"], "-o", layer_path(clip_path))

    subgroups = []
    for mesh, diffuse, normal, units in spec["subgroups"]:
        for tex in (diffuse, normal):
            texture(spec["textures"], tex, layer_path(f"{folder}\\{tex}.xbt"))
        # Far Cry 3's vertex colours meant something else; Generic would tint by them.
        xbm = material(folder, mesh, mesh.upper(), BIRD, {"DiffuseTexture1": diffuse, "NormalTexture1": normal},
                       {"VertexColorEnabled": "0", **NO_SHINE})
        mesh_path = f"{folder}\\{mesh}.xbg"
        cli("xbg", "from-fc3", spec["rig"].parent / f"{mesh}.xbg", "-o", layer_path(mesh_path),
            "--material", xbm)
        subgroups.append((units, mesh_path))

    fragment = flock_archetype(spec, rig_path, clip_path, subgroups)
    for world in WORLDS:
        out = LAYER / f"worlds/{world}/generated/entitylibrary.fcb/{spec['archetype']}"
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_bytes(fragment.encode("utf-8"))
    print(f"{name}: built")


def flock_archetype(spec, rig_path, clip_path, subgroups):
    """The birds' archetype renamed, on the flock's files and values, with one subgroup per mesh."""
    library = BIRDS_LIBRARY.read_text(encoding="utf-8").replace("\r\n", "\n")
    name_at = library.index('<value name="Name" type="String">Winged.Birds</value>')
    start = library.rindex("\n", 0, library.rindex("<object", 0, name_at)) + 1
    close = f"\n{library[start:library.index('<', start)]}</object>"
    text = library[start:library.index(close, start) + len(close)] + "\n"

    text = set_value(text, "Name", spec["name"])
    text = set_value(text, "hidName", f"Animals.{spec['name']}")
    text = set_value(text, "disEntityId", str(spec["entity_id"]))
    # Each model, the skeleton and the clip, as the birds' 7 counts theirs.
    text = set_value(text, "hidResourceCount", str(len(subgroups) + 2))
    for field, game_path in {"fileDefaultModel": subgroups[0][1], "fileDefaultSkeleton": rig_path,
                             "fileDefaultAnimationName": clip_path}.items():
        text = set_value(text, f"text_{field}", game_path)
        text = set_value(text, field, f"{path_id(game_path):08X}")
    for field, value in spec["values"].items():
        text = set_value(text, field, value)

    def files(field, game_path):
        return f'{field}="{game_path}" crc_{field}="{path_id(game_path)}"'

    pad = re.search(r"\n(\s*)<Subgroup0 ", text).group(1)
    rows = "".join(f'{pad}<Subgroup{i} iNumberOfUnits="{units}" {files("fileModel", mesh)} '
                   f'{files("fileSkeleton", rig_path)} {files("fileAnimationName", clip_path)} />\n'
                   for i, (units, mesh) in enumerate(subgroups))
    return re.sub(r"(<SubGroups>\n).*?(\s*<New )", lambda m: m.group(1) + rows.rstrip("\n") + m.group(2), text,
                  count=1, flags=re.S)


def animal_clips(name):
    """(donor clip, new clip, Far Cry 3 clip), one per clip the animal's movement branches play."""
    spec = ANIMALS[name]
    return [(DONOR_CLIPS.format(stem), f"{spec['folder']}\\animations\\{name}_fulb_{stem}_nowep_i1.mab", fc3)
            for stem, fc3 in spec["clip_map"].items()]


def action_clips(name):
    """(donor clip beside it, new clip, Far Cry 3 clip), one per action the animal's brain can start, and its death."""
    return [(DONOR_CLIPS.format(beside), action_clip(name, action), fc3)
            for action, (fc3, beside) in ANIMALS[name].get("actions", {}).items()]


def one_shots(spec):
    """The actions a brain starts as one-shot moves: every one but the death, which the death state plays."""
    return [action for action in spec.get("actions", {}) if action != "die"]


def action_clip(name, action):
    return f"{ANIMALS[name]['folder']}\\animations\\{name}_fulb_{action}_+000fw_nowep_i1.mab"


def action_state(name, action):
    return f"{name.capitalize()}_{action.capitalize()}"


def move_graph():
    """Every animal's species branches cloned into one graph, staged as the states that differ from retail."""
    with tempfile.TemporaryDirectory() as scratch:
        graph = MOVEMGR
        for name, spec in ANIMALS.items():
            tsv = Path(scratch) / f"{name}.tsv"
            tsv.write_text("".join(f"{donor}\t{clip}\n" for donor, clip, _ in animal_clips(name)), encoding="utf-8")
            out = Path(scratch) / f"{name}.bin"
            cli("move", "clone-channel", graph, out, "--channel", ANIMAL_SPECIES,
                "--from", DONOR_SPECIES, "--to", spec["species"], "--map", tsv)
            graph = out
        fragments = layer_path(r"graphics\move\movemgr.bin")
        shutil.rmtree(fragments, ignore_errors=True)
        cli("move", "fragments", graph, "--base", MOVEMGR, "--out", fragments)
    for name, spec in ANIMALS.items():
        for action in one_shots(spec):
            state = action_state(name, action)
            xml = ONE_SHOT_STATE.format(state=path_id(state), species=spec["species"], clip=path_id(action_clip(name, action)))
            (fragments / f"{state}.{path_id(state)}.xml").write_bytes(xml.encode("utf-8"))
        if "death_ragdoll" in spec:
            die_by_clip(fragments, name, spec["species"], spec["death_ragdoll"])


def die_by_clip(fragments, name, species, ragdoll):
    """Points the species' branch of the death state at the animal's own death clip, played once under the given
    ragdoll control, where every other species loops an idle under its ragdoll (control 1)."""
    path = next(fragments.glob("Quadruped_Die.*.xml"))
    branches = re.split(r'(?=\n  <obj n="CMoveDescriptor" class="CMoveGroup")', path.read_text(encoding="utf-8"))
    for i, branch in enumerate(branches):
        if f'<s32 n="m_Value" v="{species}" />' in branch:
            branch = re.sub(r'(m_animNameHash" v=")\d+', rf"\g<1>{path_id(action_clip(name, 'die'))}", branch)
            branch = re.sub(r'(m_ragdollController" v=")\d+', rf"\g<1>{ragdoll}", branch)
            branches[i] = re.sub(r'(m_loopOverride" v=")\d+', r"\g<1>0", branch)
    path.write_bytes("".join(branches).encode("utf-8"))


def gosm():
    """The animal state machine's idle state with a sink per action, and a state per action playing its move."""
    folder = layer_path(r"scripts\game\objects\animals\statemachine\animalquadruped.gosm.xml")
    shutil.rmtree(folder, ignore_errors=True)
    folder.mkdir(parents=True)
    retail = GOSM.read_bytes().decode("utf-8")
    idle = re.search(rf'\t<State FullName="{re.escape(GOSM_STATES)}Idle".*?\r\n\t</State>', retail, re.S).group(0)
    sinks, states = [], []
    for name, spec in ANIMALS.items():
        for action in one_shots(spec):
            state = action_state(name, action)
            sinks.append(GOSM_SINK.format(states=GOSM_STATES, state=state, signal=f"start_{name}_{action}"))
            states.append((state, GOSM_ACTION_STATE.format(states=GOSM_STATES, state=state)))
    idle = idle.replace("\r\n\t</State>", "".join(sinks) + "\r\n\t</State>")
    for state, xml in [("Idle", idle)] + states:
        text = "\r\n".join(line[1:] if line.startswith("\t") else line for line in xml.split("\r\n"))
        (folder / gosm_fragment(GOSM_STATES + state)).write_bytes(text.encode("utf-8"))


def gosm_fragment(full_name):
    return full_name.replace("::", "__").replace("/", "_") + ".xml"


def register_clips(pairs):
    """Writes each world's depload fragments: every resource that lists a donor clip, its retail children followed by
    the new clips standing in for that donor, as `depload add --fragment` writes one."""
    for world, dat in WORLDS.items():
        listing = (MAIN / f"tmp/derived/depload/{'tmpla' if world == 'testrange' else world}_depload.xml")
        children = {int(parent): re.findall(r'<(\w+)[^>]*?crc_ID="(\d+)"', body) for parent, body in
                    re.findall(r'<Resource[^>]*crc_ID="(\d+)"[^>]*>(.*?)</Resource>', listing.read_text(encoding="utf-8-sig"),
                               re.S)}
        parents = {}
        for parent, kids in children.items():
            for _, child in kids:
                parents.setdefault(int(child), []).append(parent)
        added = {}
        for donor, clip in pairs:
            for parent in parents.get(path_id(donor), []):
                added.setdefault(parent, {})[path_id(clip)] = None
        out_dir = LAYER / f"worlds/{world}/generated/{dat.name}"
        shutil.rmtree(out_dir, ignore_errors=True)
        out_dir.mkdir(parents=True)
        for parent, clips in added.items():
            lines = [f'<Resource crc_ID="{parent}">', *[f'\t<{tag} crc_ID="{child}" />' for tag, child in children[parent]],
                     *[f'\t<CAnimationResource crc_ID="{clip}" />' for clip in clips], "</Resource>"]
            (out_dir / f"{parent}.xml").write_bytes("\r\n".join(lines).encode("utf-8"))


def voices():
    """Every animal's voice as Far Cry 2 banks under the mod's own ids, counted up in ANIMALS' order:
    {animal: {archetype sound field: event id}}."""
    out_dir = LAYER / "soundbinary"
    shutil.rmtree(out_dir, ignore_errors=True)
    out_dir.mkdir(parents=True)
    next_id, ids = FIRST_SOUND_ID, {}
    for name, spec in ANIMALS.items():
        ids[name] = {}
        for field, (bank, container, like) in spec.get("voice", {}).items():
            with tempfile.TemporaryDirectory() as scratch:
                wavs, source = Path(scratch) / "wav", Path(scratch) / "bank"
                cli("spk", "from-fc3", FC3_SOUNDS / f"{bank}.spk", *(["--container", container] if container else []),
                    "-o", wavs)
                cli("spk", "new", f"0x{next_id:08x}", *sorted(wavs.glob("*.wav")), "--like", like, "-o", source)
                xml = source / f"{next_id:08x}.xml"
                cli("spk", "encode", xml, "-o", out_dir / f"{next_id:08x}.spk")
                last = max(int(i, 16) for i in re.findall(r'id="0x([0-9a-f]{8})"', xml.read_text(encoding="utf-8")))
            ids[name][field] = next_id
            next_id = last + 1
    return ids


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("animals", nargs="*", default=[*ANIMALS, *FLOCKS])
    args = parser.parse_args()
    for name in args.animals:
        if name in FLOCKS:
            build_flock(name)
    # Every animal's voices, depload entries, movement branches and actions are staged together.
    if any(name in ANIMALS for name in args.animals):
        sounds = voices()
        for name in args.animals:
            if name in ANIMALS:
                build(name, sounds[name])
        register_clips([(donor, clip) for name in ANIMALS for donor, clip, _ in animal_clips(name) + action_clips(name)])
        move_graph()
        gosm()


main()
