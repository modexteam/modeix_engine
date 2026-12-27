from pathlib import Path
from xml.etree import ElementTree as ET

assets = Path(__file__).resolve().parents[1] / 'gamedata'
ui = assets / 'configs/ui'


def texture(name):
    asset = assets / 'textures' / (name.replace('\\', '/') + '.dds')
    assert asset.read_bytes()[:4] == b'DDS ', asset


for suffix, pda_origin in (('', 0), ('_16', 102), ('_21', 102)):
    inv = ET.parse(ui / f'actor_menu{suffix}.xml')
    for node in ('shell', 'equipment_back', 'bag_back'):
        texture(inv.findtext(f'./new_inventory_layout/{node}/texture'))
    assert inv.find('new_inventory_layout/shell').attrib['width'] == '1024'
    texture(inv.findtext('actor_preview/texture'))
    texture(inv.findtext('actor_preview/fallback/texture'))
    texture(inv.findtext('helmet_over/texture'))
    texture(inv.findtext('belt_list_over/texture'))
    for index in range(4):
        texture(inv.findtext(f'new_inventory_layout/quick_empty_{index}/texture'))
    assert not (assets / 'textures/ui/modeix_preview_studio.dds').exists()
    assert inv.find('actor_preview/viewport') is not None
    assert all(inv.find(f'new_inventory_layout/{node}') is not None for node in
               ('power', 'stats_back', 'belt_back', 'drop_hint'))
    for slot in inv.findall('inventory_slot_wnd/slot'):
        if slot.find('slot_dragdrop') is not None:
            texture(slot.findtext('slot_plate/texture'))
            texture(slot.findtext('slot_highlight/texture'))
            texture(slot.findtext('slot_empty_icon/texture'))
            label = slot.findtext('slot_label/text')
            assert label.startswith('st_modeix_slot_'), label
            for language in ('eng', 'rus'):
                strings = ET.parse(assets / f'configs/text/{language}/st_modeix_parkour_ui.xml')
                assert strings.find(f"string[@id='{label}']/text").text
            if slot.find('slot_dragdrop').get('inventory_icon_width'):
                assert slot.find('slot_item_name') is not None
                if slot.find('slot_progress') is not None:
                    assert slot.findtext('slot_condition_warning/text') == '!'


    for node in ('actor_ch_info', 'actor_money_static', 'actor_state_info', 'dragdrop_bag'):
        widget = inv.find(node)
        assert {'x', 'y', 'other_x', 'other_y'} <= widget.attrib.keys(), node
    assert inv.find('exit_button').get('auto_position') == '0'
    for state in ('e', 'h', 't', 'd'):
        texture(inv.findtext(f'inventory_exit_button/texture_{state}'))
    for tag in ('fire', 'strike', 'shock', 'wound', 'acid', 'radia', 'psi', 'explosion', 'fire_wound', 'power'):
        texture(inv.findtext(f'actor_state_info/{tag}_sensor/state_progress/progress/texture'))

    pda_suffix = '_16' if suffix == '_21' else suffix
    pda = ET.parse(ui / f'pda{pda_suffix}.xml')
    assert pda.find('tab').get('auto_rearrange') == '0'
    texture(pda.findtext('studio_shell/texture'))
    assert int(pda.find('background_static').attrib['x']) == pda_origin
    tabs = pda.findall('tab/button')
    assert len(tabs) == 6
    assert len({int(t.attrib['width']) for t in tabs}) == 1
    gaps = [int(b.attrib['x']) - (int(a.attrib['x']) + int(a.attrib['width'])) for a, b in zip(tabs, tabs[1:])]
    assert gaps and len(set(gaps)) == 1 and gaps[0] > 0
    for tab in tabs:
        for state in ('e', 'd', 'h', 't'):
            texture(f'{tab.findtext("texture")}_{state}')
    for state in ('e', 'h', 't'):
        texture(pda.findtext(f'close_button/texture_{state}'))
print('Fullscreen inventory and PDA layouts, textures and tab spacing verified')

# Inventory fonts are shipped as shared files; older UI families remain language-local.
from struct import unpack_from
for name, expected_weight in (('regular', 400), ('semibold', 600)):
    font = (assets / f'fonts/modeix/plex-{name}.ttf').read_bytes()
    signature, count = unpack_from('>4sH', font)
    assert signature == b'\0\1\0\0'
    tables = {}
    for index in range(count):
        tag, _, offset, length = unpack_from('>4sIII', font, 12 + 16 * index)
        assert offset + length <= len(font)
        tables[tag] = offset
    assert unpack_from('>H', font, tables[b'OS/2'] + 4)[0] == expected_weight
    cmap = tables[b'cmap']
    maps = unpack_from('>H', font, cmap + 2)[0]
    ranges = []
    for index in range(maps):
        _, _, offset = unpack_from('>HHI', font, cmap + 4 + 8 * index)
        table = cmap + offset
        if unpack_from('>H', font, table)[0] == 4:
            segments = unpack_from('>H', font, table + 6)[0] // 2
            ends = unpack_from(f'>{segments}H', font, table + 14)
            starts = unpack_from(f'>{segments}H', font, table + 16 + 2 * segments)
            ranges.extend(zip(starts, ends))
    assert all(any(start <= ord(ch) <= end for start, end in ranges) for ch in 'AaЯяЁё'), name
assert 'SIL OPEN FONT LICENSE' in (assets / 'fonts/modeix/OFL.txt').read_text(encoding='utf-8')
