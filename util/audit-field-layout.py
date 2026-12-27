#!/usr/bin/env python3
"""Measure field UI XML, without pretending XML hierarchy is the engine's window tree."""
from argparse import ArgumentParser
from collections import Counter
from dataclasses import dataclass
from decimal import Decimal, InvalidOperation
from itertools import combinations
from pathlib import Path
from xml.etree import ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
UI = ROOT / 'gamedata/configs/ui'
REPORT = ROOT / 'doc/field-ui-geometry.tsv'
PATTERNS = ('actor_menu*.xml', 'inventory_new*.xml', 'inventory_upgrade*.xml',
            'pda*.xml', 'item_inspect.xml')
GEOMETRY = ('x', 'y', 'width', 'height')


@dataclass(frozen=True)
class Rect:
    x: Decimal
    y: Decimal
    width: Decimal
    height: Decimal

    @property
    def right(self):
        return self.x + self.width

    @property
    def bottom(self):
        return self.y + self.height

    def contains(self, child):
        return (self.x <= child.x and self.y <= child.y and
                child.right <= self.right and child.bottom <= self.bottom)

    def overlaps(self, other):
        return (max(self.x, other.x) < min(self.right, other.right) and
                max(self.y, other.y) < min(self.bottom, other.bottom))

    def local(self):
        return Rect(Decimal(0), Decimal(0), self.width, self.height)

    def move(self, x=0, y=0):
        return Rect(self.x + x, self.y + y, self.width, self.height)


def box(node):
    return Rect(*(Decimal(node.attrib[key]) for key in GEOMETRY))


def at(root, path):
    node = root.find(path)
    if node is None:
        raise AssertionError(f'missing {path}')
    return box(node)


def inside(parent, child, label):
    assert parent.contains(child), f'{label}: {child} escapes {parent}'


def separated(named):
    for (name, a), (other, b) in combinations(named.items(), 2):
        assert not a.overlaps(b), f'{name} overlaps {other}: {a}, {b}'


def row(root, path, parent):
    children = {p: at(root, p) for p in path}
    for key, rect in children.items():
        inside(parent, rect, key)
    separated(children)


def measure_tree(node, file, path, rows):
    # Include partial entries (for example anchors and text offsets). Their
    # missing dimensions can be content-driven, so do not invent a runtime size.
    if any(key in node.attrib for key in GEOMETRY):
        raw = [node.get(key, '') for key in GEOMETRY]
        try:
            nums = [Decimal(value) if value else None for value in raw]
            if any(value is not None and not value.is_finite() for value in nums):
                raise InvalidOperation
        except InvalidOperation as error:
            raise AssertionError(f'{file}:{path}: invalid geometry {raw}') from error
        right = str(nums[0] + nums[2]) if nums[0] is not None and nums[2] is not None else ''
        bottom = str(nums[1] + nums[3]) if nums[1] is not None and nums[3] is not None else ''
        rows.append('\t'.join(value or '-' for value in (file, path, *raw, right, bottom)))
    counts = Counter(child.tag for child in node)
    seen = Counter()
    for child in node:
        seen[child.tag] += 1
        key = f'{child.tag}[{seen[child.tag]}]' if counts[child.tag] > 1 else child.tag
        measure_tree(child, file, f'{path}/{key}', rows)


def validate_inventory(xml):
    layout = xml.find('new_inventory_layout')
    panel = {key: at(layout, key) for key in ('bag_back', 'equipment_back', 'belt_back', 'stats_back')}
    separated({**panel, 'actor_preview': at(xml, 'actor_preview')})
    inside(panel['bag_back'], at(xml, 'dragdrop_bag'), 'backpack')
    bag = xml.find('dragdrop_bag')
    assert bag.get('concept_grid') == '1' and bag.get('cols_num') == '4'
    assert bag.get('other_cols_num') == '7' and bag.get('unlimited') == '1'
    assert 4 * int(bag.get('cell_width')) + 3 * int(bag.get('cell_sp_x')) < box(bag).width
    inside(panel['bag_back'], at(xml, 'actor_ch_info'), 'character card')
    inside(panel['stats_back'], at(xml, 'actor_state_info'), 'character status')
    row(xml.find('actor_ch_info'),
        ['community_caption', 'community_static', 'rank_caption', 'rank_static',
         'reputation_caption', 'reputation_static'], at(xml, 'actor_ch_info').local())
    character = xml.find('actor_ch_info')
    alternate = {}
    for child in character:
        if child.get('inventory_x') is not None:
            alternate[child.tag] = Rect(*(Decimal(child.get(f'inventory_{key}')) for key in GEOMETRY))
    assert len(alternate) == 8
    for name, rect in alternate.items():
        inside(box(character).local(), rect, name)
    separated(alternate)
    inside(at(layout, 'portrait_frame'), alternate['icon'].move(box(character).x, box(character).y), 'portrait')
    inside(at(xml, 'actor_preview').local(), at(xml, 'actor_preview/viewport'), 'character viewport')
    inside(at(xml, 'actor_preview/viewport'), at(xml, 'actor_preview/fallback'), 'preview fallback')
    state = xml.find('actor_state_info')
    sensors = ['fire_sensor', 'strike_sensor', 'shock_sensor', 'wound_sensor', 'acid_sensor',
               'radia_sensor', 'psi_sensor', 'explosion_sensor', 'fire_wound_sensor', 'power_sensor']
    row(state, sensors + ['health_state', 'bleeding_state', 'radiation_state'], box(state).local())
    for sensor in sensors:
        node = state.find(sensor)
        row(node, ['caption', 'state_progress'], box(node).local())
        assert node.find('state_progress').get('segments') == '10'
    exit_position = at(xml, 'inventory_exit_button')
    drop_zone = at(xml, 'dragdrop_trash')
    assert drop_zone == at(layout, 'drop_frame') == at(layout, 'drop_hint')
    footer_bounds = Rect(Decimal(0), Decimal(709), Decimal(1024), Decimal(59))
    inside(footer_bounds, exit_position, 'inventory exit')
    inside(footer_bounds, drop_zone, 'inventory drop zone')
    separated({'exit': exit_position, 'drop zone': drop_zone})
    weight_widgets = ['weight_heading', 'weight_warning', 'weight_meter', 'weight_readout']
    bag_area = panel['bag_back']
    row(layout, weight_widgets, Rect(bag_area.x, Decimal(709), bag_area.width, Decimal(59)))
    cards = {str(index): box(plate) for index, plate in enumerate(
        xml.findall('inventory_slot_wnd/slot/slot_plate'))}
    assert len(cards) >= 8, 'inventory equipment slots must remain available'
    separated(cards)
    slots = {int(node.get('id', str(index))): node for index, node in
             enumerate(xml.findall('inventory_slot_wnd/slot'), 1)}
    assert slots[1].findtext('slot_label/text') == 'st_modeix_slot_knife'
    assert slots[24].findtext('slot_label/text') == 'st_modeix_slot_secondary'
    assert at(slots[24], 'slot_plate').y < at(slots[1], 'slot_plate').y
    for key in ('dossier_rule_1', 'dossier_rule_2'):
        inside(panel['bag_back'], at(layout, key), key)
    helmet = next(node for node in xml.findall('inventory_slot_wnd/slot')
                  if node.findtext('slot_label/text') == 'st_modeix_slot_helmet')
    inside(at(helmet, 'slot_plate'), at(xml, 'helmet_over'), 'helmet lock')
    cells = xml.find('dragdrop_belt')
    drop = box(cells)
    inside(panel['belt_back'], drop, 'belt hit area')
    highlight = at(xml, 'artefact_slot_highlight')
    blocker = at(xml, 'belt_list_over')
    pitch = int(cells.get('cell_width')) + int(cells.get('cell_sp_x'))
    for name in ('artefact_slot_highlight', 'belt_list_over'):
        assert int(xml.find(name).get('dx')) == pitch, name
    for i in range(int(cells.get('cols_num'))):
        plate = at(layout, f'belt_cell_{i}')
        inside(panel['belt_back'], plate, f'belt plate {i}')
        inside(plate, Rect(drop.x + i * pitch, drop.y, Decimal(cells.get('cell_width')), drop.height), f'belt cell {i}')
        assert plate == highlight.move(i * pitch) == blocker.move(i * pitch), f'belt overlays {i}'
    for node in xml.findall('inventory_slot_wnd/slot'):
        if (drop_node := node.find('slot_dragdrop')) is not None:
            plate = at(node, 'slot_plate')
            inside(panel['equipment_back'], plate, 'equipment plate')
            inside(plate, box(drop_node), 'equipment drop target')
            labels = [name for name in ('slot_label', 'slot_empty_icon', 'slot_item_name', 'slot_condition_warning')
                      if node.find(name) is not None]
            row(node, labels, plate)
    quick = xml.find('dragdrop_quick_slots')
    total = int(quick.get('cols_num'))
    width = int(quick.get('cell_width'))
    spacing = int(quick.get('cell_sp_x'))
    assert box(quick).width == total * width + (total - 1) * spacing
    assert width + spacing == int(xml.find('quick_slot_highlight').get('dx'))
    inside(panel['equipment_back'], box(quick), 'quick use slots')
    row(layout, [f'quick_card_{i}' for i in range(total)], panel['equipment_back'])
    for i in range(total):
        row(layout, [f'quick_key_{i}', f'quick_name_{i}', f'quick_empty_{i}'], at(layout, f'quick_card_{i}'))
        inside(at(layout, f'quick_card_{i}'), Rect(box(quick).x + i * (width + spacing),
            box(quick).y, Decimal(width), box(quick).height), f'quick hit area {i}')


def validate_pda(xml, tasks):
    row(xml, ['caption_static', 'tab', 'close_button', 'clock_wnd'], at(xml, 'main'))
    tabs = xml.find('tab')
    buttons = {button.get('id'): box(button) for button in tabs.findall('button')}
    assert len(buttons) == len(tabs.findall('button'))
    for name, button in buttons.items():
        inside(box(tabs).local(), button, name)
    separated(buttons)
    bar = at(tasks, 'center_background')
    row(tasks, ['btn_second_task', 'filter_treasures', 'filter_primary_objects',
                'filter_secondary_tasks', 'filter_quest_npcs'], bar)
    assert bar.bottom <= at(tasks, 'map_wnd/main_wnd').y
    card = tasks.find('second_task_wnd')
    row(card, ['t_caption', 't_counter', 'btn_close', 'restore_hidden', 'task_list'], at(card, 'background_card'))
    row(card.find('task_item'), ['st_story', 'name', 'btn_hide', 'btn_focus'], at(card, 'task_item').local())
    legend = tasks.find('map_legend_wnd')
    row(legend, ['t_caption', 'btn_close', 'legend_list'], box(legend).local())
    list_area = at(legend, 'legend_list').local()
    for item in legend.findall('legend_list/item'):
        inside(list_area, box(item), 'legend item template')
        row(item, ['image', 'text_static'], box(item).local())


def validate_readers(ranks, progression):
    row(ranks, ['rank_frame', 'bio_frame'], at(ranks, 'root').local())
    row(ranks, ['rank_header', 'column_place', 'column_name', 'column_rank', 'stalkers'],
        at(ranks, 'rank_frame'))
    row(ranks, ['bio_header', 'character_info'], at(ranks, 'bio_frame'))
    row(ranks.find('character_info'), ['icon_static', 'profile_button', 'name_static', 'biography_list'],
        at(ranks, 'character_info').local())
    row(progression, ['index_frame', 'reader_frame'], at(progression, 'root').local())
    row(progression, ['index_header', 'articles'], at(progression, 'index_frame'))
    row(progression, ['reader_header', 'reader'], at(progression, 'reader_frame'))


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument('--write', action='store_true', help='refresh the detailed geometry report')
    args = parser.parse_args()
    paths = sorted({path for pattern in PATTERNS for path in UI.glob(pattern)})
    trees = {path.name: ET.parse(path).getroot() for path in paths}
    for suffix in ('', '_16', '_21'):
        validate_inventory(trees[f'actor_menu{suffix}.xml'])
    for suffix in ('', '_16'):
        validate_pda(trees[f'pda{suffix}.xml'], trees[f'pda_tasks{suffix}.xml'])
        validate_readers(trees[f'pda_ranks{suffix}.xml'], trees[f'pda_progression{suffix}.xml'])
    rows = ['file\txml_path\tx\ty\twidth\theight\tlocal_right\tlocal_bottom']
    for filename, tree in trees.items():
        measure_tree(tree, filename, f'/{tree.tag}', rows)
    text = '\n'.join(rows) + '\n'
    if args.write:
        REPORT.write_text(text, encoding='utf-8', newline='\n')
    else:
        assert REPORT.read_text(encoding='utf-8') == text, 'geometry report is stale; run with --write'
    print(f'Checked {len(trees)} XML layouts and recorded {len(rows)-1} coordinate entries')


if __name__ == '__main__':
    main()
