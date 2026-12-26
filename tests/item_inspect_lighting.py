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
