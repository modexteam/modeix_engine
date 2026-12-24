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
for name in ('profile_button', 'profile_back', 'profile_viewport', 'profile_weapons', 'profile_unavailable', 'profile_lock'):
    assert ranks.find(name) is not None, name
assert ranks.find('./character_info/hours_static') is not None
for locale in ('eng', 'rus'):
    strings = {entry.get('id') for entry in ET.parse(CFG / 'text' / locale / 'st_modeix_parkour_ui.xml').iter('string')}
    assert {'kb_parkour', 'st_modeix_climb', 'st_modeix_profile_back', 'st_modeix_profile_weapons'} <= strings
print('Equipment slots, default keys and PDA/profile assets verified')
