import unittest

import apply_lab_content_additions as apply
import kv_merge
import rope_motion
import stage_linkrope as s

HOOK = b'\t"0"\t"AE_ACTIVATE_STATE_CHANGE_CONDITION\tHookAimBegin"\r\n'
ROPE = b'\t"0"\t"AE_ACTIVATE_STATE_CHANGE_CONDITION\tRopeDirectThrowImmediately"\r\n'
SHADOW = (b'\t"0"\t"AE_ACTIVATE_SHADOW_STATE\tCheckRopeAimMode"\r\n\t"-1"\r\n\t{\r\n'
          b'\t\t"event"\t"AE_DEACTIVATE_SHADOW_STATE\tCheckRopeAimMode"\r\n\t}\r\n')
LAST = b'\t"5"\t"AE_KEY_CLEAR"\r\n'


def script(name: bytes, *lines: bytes) -> bytes:
    return b'"' + name + b'"\r\n{\r\n' + b''.join(lines) + b'}\r\n'


class RopeLineTests(unittest.TestCase):
    def test_lines_go_after_the_line_they_follow_in_the_na(self):
        base = script(b'idle', HOOK, b'\t// \xc8\xad comment\r\n', LAST)
        out, changed, absent = s.with_rope_lines(base, script(b'idle', HOOK, ROPE, SHADOW, LAST))
        self.assertEqual(out, script(b'idle', HOOK, ROPE, SHADOW, b'\t// \xc8\xad comment\r\n', LAST))
        self.assertEqual((changed, absent), (['idle'], []))
        self.assertTrue(s.only_adds(base, out))
        self.assertEqual(s.with_rope_lines(out, script(b'idle', HOOK, ROPE, SHADOW, LAST))[0], out)

    def test_a_comment_is_not_a_line_and_other_na_lines_stay_out(self):
        base = script(b'idle', LAST)
        source = script(b'idle', b'\t//' + ROPE, b'\t"0"\t"AE_NEW\t1"\r\n', LAST)
        self.assertEqual(s.with_rope_lines(base, source), (base, [], []))

    def test_without_a_known_line_before_it_goes_first(self):
        out, _changed, _absent = s.with_rope_lines(script(b'idle', LAST), script(b'idle', HOOK, ROPE, LAST))
        self.assertEqual(out, script(b'idle', ROPE, LAST))

    def test_a_block_the_169_lacks_is_reported(self):
        base = script(b'idle', LAST)
        self.assertEqual(s.with_rope_lines(base, script(b'fly', ROPE)), (base, [], ['fly']))

    def test_the_second_block_of_a_name_is_the_second(self):
        base = script(b'run', HOOK) + script(b'run', LAST)
        out, _changed, _absent = s.with_rope_lines(base, script(b'run', HOOK) + script(b'run', LAST, ROPE))
        self.assertEqual(out, script(b'run', HOOK) + script(b'run', LAST, ROPE))

    def test_the_includes_of_events_and_action_states(self):
        hook, rope = (b'\t"$include$"\t"models/player/_anim/commonmotion_%s.txt"\r\n' % n for n in (b'hook', b'rope'))
        out, _changed, _absent = s.with_rope_lines(script(b'$header$', hook), script(b'$header$', hook, rope))
        self.assertEqual(out, script(b'$header$', hook, rope))
        hook, rope = (b'\t"include"\t"scripts/actionstate/common_state_%s.txt"\r\n' % n for n in (b'hook', b'rope'))
        out, changed, _absent = s.with_rope_lines(script(b'PlayerActionState', script(b'Header', hook)),
                                                  script(b'PlayerActionState', script(b'Header', hook, rope)))
        self.assertEqual(out, script(b'PlayerActionState', script(b'Header', hook, rope)))
        self.assertEqual(changed, ['PlayerActionState/Header'])

    def test_a_line_too_deep_to_carry_is_an_error(self):
        with self.assertRaises(s.RopeError):
            s.with_rope_lines(script(b'a', script(b'b', script(b'c', LAST))), script(b'a', script(b'b', script(b'c', ROPE))))


class OnlyKickTests(unittest.TestCase):
    @staticmethod
    def states(*ways: bytes) -> bytes:
        return script(b'PlayerActionState', script(b'ShadowState', script(
            b'ShieldMoving', *(script(b'success_condition', w) for w in ways), script(b'OnBegin', LAST))))

    def test_the_kick_condition_goes_after_the_ways_out_the_169_has(self):
        broken, key = (b'"next_state"\t"%s"\r\n' % n for n in (b'ShieldMoveAttackBegin', b'Kick'))
        only = script(b'required_action_state_conds', b'"condition"\t"As_Cond_Only_Kick"\r\n') + key
        base = self.states(broken, key)
        out = s.with_only_kick(base, self.states(broken, key, key, only))
        self.assertEqual(out, self.states(broken, key, only))
        self.assertEqual(s.with_only_kick(out, self.states(only)), out)
        with self.assertRaises(s.RopeError):
            s.with_only_kick(base, self.states(broken))


class SharedScriptTests(unittest.TestCase):
    def test_the_group_keeps_the_chain_and_its_events_only(self):
        names = [b'ladder_idle', *(n.encode() for n in s.GROUP_SEQUENCES)]
        source = script(b'rope', *(b'\t"sequence"\t"%s"\r\n' % n for n in names),
                        b'\t"OnEnd"\r\n\t{\r\n\t\t"event"\t"AE_CUSTOM_WEAPON_EVENT\tfallen"\r\n\t}\r\n')
        group = kv_merge.parse(s.rope_group(source)).children[0]
        self.assertEqual([c.value for c in group.children if c.key == 'sequence'], list(s.GROUP_SEQUENCES))
        self.assertEqual(group.children[-1].children[0].value, 'AE_CUSTOM_WEAPON_EVENT\tfallen')
        base = script(b'gather', LAST)
        self.assertEqual(s.merged(base, s.rope_group(source), ('chain_move',)), base + s.rope_group(source))
        with self.assertRaises(s.RopeError):
            s.rope_group(script(b'rope', LAST))

    def test_blocks_only(self):
        source = script(b'a', LAST) + script(b'b', ROPE)
        self.assertEqual(s.blocks_only(source, ('b',)), script(b'b', ROPE))
        with self.assertRaises(s.RopeError):
            s.blocks_only(source, ('b', 'c'))

    def test_only_adds(self):
        self.assertTrue(s.only_adds(b'a\r\nb\r\n', b'a\r\nx\r\nb\r\n'))
        self.assertFalse(s.only_adds(b'a\r\nb\r\n', b'b\r\na\r\n'))
        self.assertFalse(s.only_adds(b'a\r\nb\r\n', b'a\r\nB\r\n'))


class PackagingTests(unittest.TestCase):
    def test_the_apply_script_accepts_the_paths(self):
        states = [f'scripts/actionstate/player_action_state_{c}{e}.txt' for c in s.CLASSES for e in ('', '_ex')]
        for path in [*rope_motion.includes(), *states, s.MIRI_GROUPS_EX]:
            self.assertTrue(path.startswith(apply.CONTENT_REPLACE_PREFIXES) and apply.GAME_PATH.match(path), path)
        for path in (*s.NEW_FILES, *rope_motion.includes().values()):
            self.assertTrue(path.startswith(apply.CONTENT_PREFIXES) and apply.GAME_PATH.match(path), path)

    def test_new_files_of_folders_the_169_has_join_its_packs(self):
        for path in (s.EVENTS, s.STATES, 'sound/action/action_chain_move_01.wav'):
            self.assertTrue(path.startswith(apply.INJECTED_PREFIXES), path)
        self.assertFalse(rope_motion.CLASS_MODEL.format('evy').startswith(apply.INJECTED_PREFIXES))


if __name__ == '__main__':
    unittest.main()
