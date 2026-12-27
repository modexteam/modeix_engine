from pathlib import Path
import xml.etree.ElementTree as ET

root = Path(__file__).resolve().parents[1]
assets = root / 'gamedata'
options = ('item_light_off', 'item_light_performance', 'item_light_quality')
for suffix in ('', '_16'):
    layout = ET.parse(assets / f'configs/ui/ui_mm_opt{suffix}.xml')
    combo = layout.find('./video_adv/list_r_item_inspect_lighting/options_item')
    assert combo is not None and combo.attrib['entry'] == 'r_item_inspect_lighting'
    assert 'depend' not in combo.attrib
for lang in ('rus', 'eng'):
    strings = ET.parse(assets / f'configs/text/{lang}/ui_st_mm.xml')
    for token in (*options, 'ui_mm_r_item_inspect_lighting'):
        assert strings.find(f'./string[@id="{token}"]/text').text
for renderer in ('r1', 'r1_1', 'r2', 'd3d11'):
    path = assets / f'shaders/{renderer}'
    for shader in ('item_inspect', 'item_inspect_unlit', 'item_inspect_studio'):
        assert f'begin("{shader}", "item_inspect")' in (path / (shader + '.lua')).read_text()
        assert (path / (shader + '.vs.hlsl')).is_file()
    assert (path / 'item_inspect.ps.hlsl').is_file()
print('Item preview presets, both graphics layouts and RU/EN strings verified')

for suffix in ('', '_16'):
    layout = ET.parse(assets / f'configs/ui/ui_mm_opt{suffix}.xml')
    edit = layout.find('./video_adv/edit_item_inspect_resolution')
    assert edit is not None and edit.get('num_only') == '1'
    assert edit.find('options_item').get('entry') == 'r_item_inspect_resolution'
    assert layout.find('./tab_gameplay/gameplay_advanced') is not None
    for tag, entry in [('icons', 'ui3d_cell_icons'), ('pda', 'g_3d_pda'), ('scopes', 'g_3d_scopes'), ('parkour', 'g_ledge_grab')]:
        assert layout.find(f'./tab_gameplay/opt_adv_{tag}/options_item').get('entry') == entry
assert ET.parse(assets / 'configs/ui/item_inspect.xml').findtext('./panel/texture') == r'ui\modeix_inventory_black'
