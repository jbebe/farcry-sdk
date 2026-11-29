# Tests for resolve_entities, run without game files.

import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))

from resolve_entities import entities, id_bytes, ids_in, place

BROTHER, CONVOY = "2053566035455383012", "2054397386406494860"

SECTOR = '''<object type="WorldSector">
  <object type="MissionLayer">
    <object type="Entity">
      <value name="tplCreatureType" type="String">buddies.MissionSpecific.Chiefs_Brother</value>
      <value name="hidName" type="String">MissionSpecific.Chiefs_Brother_0</value>
      <value name="disEntityId" type="Int64">2053566035455383012</value>
      <value name="hidPos" type="Vector3"><x>2322.38</x><y>3289.93</y><z>21.8382</z></value>
      <object type="Components">
        <object type="CLinks"><value name="disEntityId" type="Int64">2054397386406494860</value></object>
      </object>
    </object>
  </object>
</object>'''


def test_ids_in_finds_ids_by_their_last_byte():
    wanted = {id_bytes(BROTHER): BROTHER, id_bytes(CONVOY): CONVOY}
    data = b"\x1c\x00" + id_bytes(BROTHER) + b"\xff\x1c"
    assert ids_in(data, wanted, {bytes([k[7]]) for k in wanted}) == {id_bytes(BROTHER)}


def test_entities_reads_the_named_entity_and_its_archetype():
    found = entities(SECTOR, {BROTHER})
    assert found == {BROTHER: {"name": "MissionSpecific.Chiefs_Brother_0", "class": "",
                               "archetype_field": "tplCreatureType",
                               "archetype": "buddies.MissionSpecific.Chiefs_Brother",
                               "pos": "2322.38 3289.93 21.8382"}}


def test_place_names_level_and_sector_or_world_and_file():
    assert place("worlds/worlds/levels/w1_b_3/generated/worldsectors/worldsector4116.data.fcb") == ("w1_b_3", "sector 4116")
    assert place("worlds/worlds/worlds/world1/generated/world1.mapsdata.fcb") == ("world1", "world1.mapsdata.fcb")


if __name__ == "__main__":
    tests = [v for k, v in sorted(globals().items()) if k.startswith("test_")]
    for t in tests:
        t()
    print("%d tests passed" % len(tests))
