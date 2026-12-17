"""Looking back: a switch on every HUD element of the built templates.

usage: python look_back.py <addon folder>        (last step, after finish_options.py; running it again changes nothing)

Each element (a template's root node) of erp/hud_templates.erp and erp/hud_templates_bn.erp gets
    visible = not #view_model_data.hud_rv_<part>
The DLL (native/src/look_back.hpp) turns a part's leaf on while the rear camera is shown and the option for that part
is on. A leaf that was never written leaves the element as it was: the bound value is then the node's own, true. The
game's own switch (the HUD editor's on / off) is a node below the root and is not touched.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import erpbuild as E  # noqa: E402
from pkg import Obj, Pkg, Val, aligned, same  # noqa: E402

TEMPLATE = 'eaid://ui_package/templates/hud_dynamic_templates.ui'
VM = '#view_model_data.hud_rv_'
# part -> elements; keep in step with kParts in native/src/look_back.hpp
PARTS = {
    'dial': ['hud_f1_dial', 'hud_f1_dial_om_xm', 'hud_f2_dial'],
    'tower': ['hud_lap_counter', 'hud_session_timer_dynamic', 'hud_timing_pill_stack', 'hud_timing_pill_stack_default',
              'hud_timing_pill_stack_practice', 'hud_timing_pill_stack_qualifying', 'hud_timing_pill_stack_time_trial',
              'hud_track_position'],
    'lap': ['hud_speed_trap', 'hud_timing_position', 'hud_timing_position_practice', 'hud_timing_position_qualifying',
            'hud_timing_position_time_trial', 'hud_timing_sectors'],
    'map': ['hud_dynamic_minimap'],
    'mfd': ['hud_mfd_dynamic'],
    'mirror': ['hud_rear_view_mirror'],
    'msg': ['hud_dynamic_race_objectives', 'hud_event_status_elimination', 'hud_event_status_team_event',
            'hud_event_update_elimination', 'hud_event_update_team_event', 'hud_favourite_goals_panel',
            'hud_left_notification_dynamic', 'hud_left_notification_dynamic_p2', 'hud_notifications_dynamic',
            'hud_notifications_dynamic_p2', 'hud_pit_lane_timer', 'hud_pit_lane_timer_p2',
            'hud_pp_challenges_notifications', 'hud_pp_lap_counter', 'hud_pp_targets', 'hud_practice_notifications',
            'hud_practice_programme_graph', 'hud_practice_strategy_data',
            'hud_story_objective_panel', 'hud_story_objective_panel_detailed_info', 'hud_story_objective_panel_status',
            'hud_tutorial_message', 'hud_tutorial_notifications'],
}
# not switched: they tell the player to act now or that the connection is bad, or the game shows and hides their root
KEPT = ['excluded', 'hud_connection_warning_icons', 'hud_grid_box_indicator', 'hud_indicator_wrong_way',
        'hud_pit_stop_minigame', 'hud_pit_window', 'hud_practice_programme_graph_', 'hud_track_acclimatisation',
        'hud_track_reset', 'hud_track_reset_p2']
GROUP = 1346849109                        # the node type every switched root has


def switch(part):
    return Obj([('dbentrynegate', Val('bool', True)), ('value', Val('bool', True)), ('dbentry', Val('stri', VM + part))])


def patch(data):
    p = Pkg(data)
    part_of = {e: k for k, es in PARTS.items() for e in es}
    left, n = set(part_of), 0
    for t in p.root['Templates']:
        o = t[0]
        name = o['name'].value
        if name in KEPT:
            continue
        assert o['type'].value == GROUP, name
        part = part_of[name]              # an element this file does not know stops the build here
        left.discard(name)
        if 'visible' in o:
            assert o['visible']['dbentry'].value == VM + part, name
            continue
        at = [k for k, _v in o.items].index('nameId')
        o.items.insert(at, ('visible', switch(part)))
        n += 1
    assert not left, left
    out = p.to_bytes()
    assert same(p.root, Pkg(out).root) and aligned(out)
    return out, n


def main():
    erp = os.path.join(sys.argv[1], 'erp')
    for f in ('hud_templates.erp', 'hud_templates_bn.erp'):
        path = os.path.join(erp, f)
        res = E.read_all(path)
        assert list(res) == [TEMPLATE], list(res)
        typ, frags = res[TEMPLATE]
        out, n = patch(frags[0])
        if not n:
            print(f'{f}: already done')
            continue
        a = E.Archive(path)
        a.add(TEMPLATE, typ, [out])
        a.write(path + '.new')
        assert E.read_all(path + '.new')[TEMPLATE] == (typ, [out])
        os.replace(path + '.new', path)
        print(f'{f}: {n} elements switched, {len(frags[0])} -> {len(out)} bytes')


if __name__ == '__main__':
    main()
