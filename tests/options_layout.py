"""Check both settings layouts against their Lua XML bindings."""
import re
from pathlib import Path
from xml.etree import ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / 'gamedata'
SCOPES = {
    'icons': 'ui3d_cell_icons', 'pda': 'g_3d_pda', 'parkour': 'g_ledge_grab',
    'animation': 'g_ui_newgen_animation', 'scopes': 'g_3d_scopes',
}
paths = set()
for script in (DATA / 'scripts').glob('ui_mm_opt_*.script'):
    if script.stem.endswith('_con_cmd'):
        continue  # Not instantiated by the options dialog.
    source = re.sub(r'--\[\[.*?\]\]|--[^\n]*', '', script.read_text(encoding='cp1251'), flags=re.S)
    paths.update(re.findall(r'xml:Init\w+\s*\(\s*"([\w:]+)"\s*,', source))

for filename in ('ui_mm_opt.xml', 'ui_mm_opt_16.xml'):
    root = ET.parse(DATA / 'configs/ui' / filename).getroot()
    for path in paths:
        assert root.find(path.replace(':', '/')) is not None, (filename, path)

    game = root.find('tab_gameplay')
    video = root.find('tab_video/btn_advanced')
    scroll = root.find('main_dialog/scroll_v')
    for tag in ('gameplay_advanced', 'gameplay_basic'):
        button = game.find(tag)
        assert (button.get('x'), button.get('y')) == (video.get('x'), video.get('y'))
        assert float(button.get('y')) >= float(scroll.get('height'))
    for suffix, entry in SCOPES.items():
        option = game.find('opt_adv_' + suffix)
        assert option.findtext('texture') == 'ui_inGame2_checkbox'
        assert option.find('options_item').attrib == dict(entry=entry, group='mm_opt_gameplay')
        assert option.find('list_font') is None

print('Options layouts and checkbox bindings OK')
