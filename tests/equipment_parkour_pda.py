"""Check the shipped equipment slots, controls and PDA dossier assets."""
from pathlib import Path
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
CFG = ROOT / 'gamedata/configs'
UI = CFG / 'ui'

for name in ('actor_menu.xml', 'actor_menu_16.xml'):
    items = ET.parse(UI / name).findall('./inventory_slot_wnd/slot')
    slots = {int(item.get('id', i)): item for i, item in enumerate(items, 1)}
    assert len(slots) == len(items), name
    assert all(slots[i].find('slot_dragdrop') is not None for i in (1, 2, 3, 5, 7, 9, 12, 24)), name
    assert 4 in slots and 6 in slots and slots[4].find('slot_dragdrop') is None

controls = dict(line.split()[1:] for line in (CFG / 'ixray_settings/default_controls.ltx').read_text().splitlines()
                if line.startswith('bind '))
assert tuple(controls[action] for action in ('wpn_2', 'wpn_3', 'wpn_7', 'jump')) == ('k1', 'k2', 'k3', 'kSPACE')
commands = {item.get('exe') for item in ET.parse(UI / 'ui_keybinding.xml').iter('command')}
assert {'wpn_1', 'wpn_2', 'wpn_3', 'wpn_5', 'wpn_7', 'parkour'} <= commands

ranks = ET.parse(UI / 'pda_ranks.xml')
for name in ('profile_back', 'profile_viewport', 'profile_weapons', 'profile_unavailable', 'profile_lock'):
    assert ranks.find(name) is not None, name
assert ranks.find('./character_info/hours_static') is not None
for locale in ('eng', 'rus'):
    strings = {entry.get('id') for entry in ET.parse(CFG / 'text' / locale / 'st_modeix_parkour_ui.xml').iter('string')}
    assert {'kb_parkour', 'st_modeix_climb', 'st_modeix_profile_back', 'st_modeix_profile_weapons'} <= strings
print('Equipment slots, default keys and PDA/profile assets verified')

# Verify all equipment cards stay clear of quick-use and belt cells.
def bounds(node):
    x, y, w, h = (int(node.get(attr)) for attr in ('x', 'y', 'width', 'height'))
    return x, y, x + w, y + h


def separates(a, b):
    return a[2] <= b[0] or b[2] <= a[0] or a[3] <= b[1] or b[3] <= a[1]


for name in ('actor_menu.xml', 'actor_menu_16.xml'):
    menu = ET.parse(UI / name)
    slots = {int(slot.get('id', i)): slot for i, slot in enumerate(menu.findall('./inventory_slot_wnd/slot'), 1)}
    cards = [bounds(slots[i].find('slot_plate')) for i in (1, 2, 3, 5, 7, 9, 12, 24)]
    for index, card in enumerate(cards):
        assert all(separates(card, other) for other in cards[index + 1:]), (name, card)
        assert all(separates(card, bounds(menu.find(widget))) for widget in ('dragdrop_belt', 'dragdrop_quick_slots'))
    panel = bounds(menu.find('./new_inventory_layout/equipment_back'))
    assert all(panel[0] <= c[0] and c[2] <= panel[2] and panel[1] <= c[1] and c[3] <= panel[3] for c in cards)
    assert separates(panel, bounds(menu.find('actor_preview')))
    assert separates(panel, bounds(menu.find('dragdrop_bag')))

rank_layouts = [ET.parse(UI / name) for name in ('pda_ranks.xml', 'pda_ranks_16.xml')]
for layout in rank_layouts:
    portrait = layout.find('./character_info/icon_static')
    button = layout.find('./character_info/profile_button')
    assert int(button.get('x')) == int(portrait.get('x'))
    assert 0 < int(button.get('y')) - int(portrait.get('height')) <= 12
    assert all(layout.find(node) is not None for node in
               ('profile_viewport', 'profile_weapons', 'profile_back', 'profile_unavailable', 'profile_lock'))
