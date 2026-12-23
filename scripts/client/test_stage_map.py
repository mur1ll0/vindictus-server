"""Tests of the map reader the sectors are written with (synthetic map, no game file)."""
import math
import struct
import unittest

import stage_map as sm


def bsp(entities: str, wall: bool = False) -> bytes:
    """A flat map; with `wall`, solid between x=190 and x=210."""
    planes = struct.pack('<4fi', 1, 0, 0, 190, 0) + struct.pack('<4fi', 1, 0, 0, 210, 0)
    leafs = b''.join(struct.pack('<i52x', solid) for solid in (0, 1))
    nodes = struct.pack('<3i36x', 0, 1 if wall else -1, -1) + struct.pack('<3i36x', 1, -1, -2)
    models = struct.pack('<6f24x', 0, 0, 0, 0, 0, 0) + struct.pack('<6f24x', 590, -200, -50, 610, 200, 200)
    lumps = {0: entities.encode() + b'\0', 1: planes, 5: nodes, 10: leafs, 14: models}
    head, body = b'VBSP' + struct.pack('<i', 20), b''
    for i in range(64):
        data = lumps.get(i, b'')
        head += struct.pack('<iii4x', 8 + 64 * 16 + 4 + len(body), len(data), 0)
        body += data
    return head + struct.pack('<i', 0) + body


def entity(**values) -> str:
    return '{' + ''.join(f'"{k}" "{v}"\n' for k, v in values.items()) + '}\n'


NODES = ''.join(entity(classname='info_node', origin=f'{x} 0 0') for x in range(0, 1201, 100))
MAP = (entity(classname='info_player_start', origin='0 0 0') + NODES
       + entity(classname='func_brush', targetname='lock_brush_1', model='*1', StartDisabled='1')
       + entity(classname='trigger_once', targetname='trig_lock_1', origin='0 0 500', OnStartTouch='lock_brush_1,Enable,,0,-1')
       + entity(classname='trigger_once', targetname='trig_lock_break_1', origin='0 0 500', OnStartTouch='lock_brush_1,Disable,,0,-1')
       + entity(classname='point_servercommand', targetname='command1')
       + entity(classname='trigger_once', targetname='trig_room_1', origin='300 0 0')
       + entity(classname='trigger_once', targetname='trig_room_2', origin='800 0 0')
       + ''.join(entity(classname='info_npc_spawn_destination', targetname=n, origin=f'{x} 0 0')
                 for n, x in (('near', 400), ('far', 900), ('ledge', 450)))
       + entity(classname='info_npc_spawn_jump_destination', targetname='ledge', origin='450 0 0'))
CLOSE, BREAK = ('command1,command,force_start_touch trig_lock_1,0,-1', 'command1,command,force_start_touch trig_lock_break_1,0,-1')


def sector(point: str, trigger: str = 'trig_room_1') -> dict:
    return {'rooms': [{'trigger': trigger, 'outputs': [CLOSE], 'spawns': [f'{point} npc_gnoll normal 1'], 'clear': 'a'}],
            'clear': {'a': [BREAK]}}


class StageMapTests(unittest.TestCase):
    def test_walls_part_the_navigation_points(self):
        for wall, reached in ((False, True), (True, False)):
            stage = sm.StageMap(bsp(MAP, wall))
            self.assertEqual(stage.reach(stage.distances(stage.starts()), (1000, 0, 0)) < math.inf, reached)

    def test_the_digest_follows_the_way(self):
        text = sm.digest(sm.StageMap(bsp(MAP)))
        self.assertLess(text.index('trig_room_1'), text.index('point near'))
        self.assertLess(text.index('point near'), text.index('lock_brush_1 OFF'))
        self.assertLess(text.index('lock_brush_1 OFF'), text.index('point far'))
        self.assertIn('point ledge^', text)

    def test_a_lock_may_not_wait_for_what_it_keeps_shut_away(self):
        stage = sm.StageMap(bsp(MAP))
        self.assertEqual(sm.check(stage, sector('near')), [])
        self.assertIn('behind', sm.check(stage, sector('far'))[0])
        self.assertIn('ledge', sm.check(stage, sector('ledge'))[0])
        # The room past the lock closes it with the player inside.
        self.assertEqual(sm.check(stage, sector('far', 'trig_room_2')), [])

    def test_unknown_names_are_reported(self):
        stage = sm.StageMap(bsp(MAP))
        self.assertEqual(sm.check(stage, sector('nowhere')), ['nowhere is not in the map'])
        wrong = sector('near')
        wrong['clear'] = {'a': [BREAK.replace('command1', 'command9')]}
        self.assertIn('command9 is not in the map', sm.check(stage, wrong)[0])


if __name__ == '__main__':
    unittest.main()
