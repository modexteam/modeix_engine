"""Check the field terminal's loose textures and XML widget contracts."""
from pathlib import Path
from struct import unpack_from
from xml.etree import ElementTree as ET

root = Path(__file__).resolve().parents[1] / 'gamedata'
ui = root / 'configs/ui'


def dds(texture, suffix=''):
    path = root / 'textures' / (texture.replace('\\', '/') + suffix + '.dds')
    raw = path.read_bytes()
    assert raw[:4] == b'DDS ', path
    return unpack_from('<II', raw, 12)


atlas = ET.parse(ui / 'textures_descr/modeix_field_frame.xml').find('file')
atlas_height, atlas_width = dds(atlas.get('name'))
rects = {entry.get('id'): entry for entry in atlas.findall('texture')}


def frame(texture):
    for part in ('back', 'l', 'r', 't', 'b', 'lt', 'lb', 'rt', 'rb'):
        rect = rects[f'{texture}_{part}']
        x, y, width, height = [int(rect.get(key)) for key in ('x', 'y', 'width', 'height')]
        assert width == height == 8
        assert 0 <= x <= atlas_width - width and 0 <= y <= atlas_height - height


for suffix in ('', '_16'):
    tasks = ET.parse(ui / f'pda_tasks{suffix}.xml')
    dds(tasks.findtext('center_background/texture'))
    dds(tasks.findtext('map_wnd/main_map_frame/auto_static/texture'))
    for i in range(9):
        node = tasks.find(f'btn_nav_parent/btn_nav_{i}')
        assert node.findtext('window_name').startswith('btn_nav_')
        assert {dds(node.findtext('texture'), '_' + state) for state in 'edht'} == {(24, 24)}
    for tag in ('treasures', 'primary_objects', 'secondary_tasks', 'quest_npcs'):
        node = tasks.find(f'filter_{tag}')
        assert node.findtext('window_name') == f'filter_{tag}'
        assert {dds(node.findtext('texture'), '_' + state) for state in 'edht'} == {(24, 128)}
        assert node.find('text').get('align') == 'c'
    frame(ET.parse(ui / f'pda{suffix}.xml').findtext('hint_wnd/background/texture'))
    frame(ET.parse(ui / f'actor_menu_item{suffix}.xml').findtext('background_frame/texture'))
    for view, panels in [('pda_ranks', ('rank_frame', 'bio_frame')),
                         ('pda_progression', ('index_frame', 'reader_frame'))]:
        layout = ET.parse(ui / f'{view}{suffix}.xml')
        for panel in panels:
            frame(layout.findtext(panel + '/texture'))

print('Field terminal DDS, button states, frame slices and functional XML IDs verified')
