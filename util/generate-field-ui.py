"""Generate original Mode-IX field-terminal DDS artwork (requires Pillow)."""
from pathlib import Path
from random import Random
from PIL import Image, ImageDraw

OUT = Path(__file__).resolve().parents[1] / 'gamedata/textures/ui'
CYAN = (110, 191, 192, 255)
EDGE = (66, 85, 90, 255)
TEXT = (199, 220, 221, 255)


def save(name, image):
    image.save(OUT / f'modeix_{name}.dds')


def panel(size, top, bottom, edge=EDGE, accent=CYAN, cut=6, alpha=255, seed=7):
    w, h = size
    result = Image.new('RGBA', size)
    mask = Image.new('L', size)
    corners = [(cut, 0), (w - 1, 0), (w - 1, h - 1 - cut),
               (w - 1 - cut, h - 1), (0, h - 1), (0, cut)]
    ImageDraw.Draw(mask).polygon(corners, fill=alpha)
    rng = Random(seed)
    pixels = result.load()
    for y in range(h):
        mix = y / max(h - 1, 1)
        for x in range(w):
            grain = rng.choice((-1, 0, 0, 0, 1))
            pixels[x, y] = (*[round(a+(b-a)*mix)+grain for a, b in zip(top, bottom)], 255)
    result.putalpha(mask)
    draw = ImageDraw.Draw(result)
    draw.line(corners + [corners[0]], fill=edge)
    if accent:
        draw.line((cut + 2, 1, min(w - 4, cut + w // 7), 1), fill=accent)
    return result


def glyph(draw, icon, color, x, y):
    def line(coords):
        draw.line([(x + a, y + b) for a, b in coords], fill=color, width=2, joint='curve')
    if icon in ('up', 'down', 'left', 'right'):
        points = [(-5, 2), (0, -3), (5, 2)]
        matrices = {'up': (1, 0, 0, 1), 'down': (1, 0, 0, -1),
                    'left': (0, 1, 1, 0), 'right': (0, -1, 1, 0)}
        a, b, c, d = matrices[icon]
        line([(a*p+b*q, c*p+d*q) for p, q in points])
    elif icon in ('plus', 'minus'):
        line([(-5, 0), (5, 0)])
        if icon == 'plus':
            line([(0, -5), (0, 5)])
    elif icon == 'close':
        line([(-4, -4), (4, 4)]); line([(4, -4), (-4, 4)])
    elif icon == 'center':
        draw.ellipse((x-5,y-5,x+5,y+5), outline=color, width=1)
        line([(0,-7),(0,-3)]); line([(0,3),(0,7)])
        line([(-7,0),(-3,0)]); line([(3,0),(7,0)])
    elif icon == 'legend':
        for offset in (-4, 0, 4):
            line([(-5, offset), (5, offset)])
    elif icon == 'reset':
        draw.arc((x-6,y-6,x+6,y+6), 35, 320, fill=color, width=2)
        line([(2,-4),(5,-4),(5,-7)])
    elif icon == 'check':
        line([(-4, 0),(-1, 3),(5,-4)])


states = {
    'e': ((34, 44, 49), (20, 28, 32), EDGE, (111, 138, 141, 255)),
    'h': ((46, 65, 70), (27, 44, 47), (111, 170, 174, 255), TEXT),
    't': ((50, 75, 78), (29, 53, 57), CYAN, CYAN),
    'd': ((32, 37, 39), (24, 28, 31), (53, 61, 64, 255), (103, 118, 121, 255)),
}


def button(name, icon=None, size=(128, 32)):
    for state, (top, bottom, edge, color) in states.items():
        image = panel(size, top, bottom, edge, color if state in 'th' else None, cut=3)
        if icon and (icon != 'check' or state == 't'):
            x, y = size[0]//2, size[1]//2
            glyph(ImageDraw.Draw(image), icon, color if state == 'd' else TEXT, x, y)
        save(f'{name}_{state}', image)


for name, size, top, bottom in (
    ('ui_shell', (512, 384), (21,28,31), (11,16,18)),
    ('ui_column', (128,256), (35,43,46), (22,29,32)),
    ('ui_slot', (64,64), (31,39,42), (21,27,30)),
    ('field_task', (256,32), (44,57,61), (25,34,39)),
):
    image = panel(size,top,bottom)
    draw = ImageDraw.Draw(image)
    if name in ('ui_pda','ui_shell'):
        w,h = size
        for x in range(14, 68, 7):
            draw.line((x,h-13,x+4,h-19), fill=(57,77,79,255))
        draw.line((14,11,w-15,11), fill=(74,94,97,255))
        draw.line((w-58,11,w-15,11), fill=CYAN)
    save(name, image)

# Preserve the item silhouette underneath slot selection and focus artwork.
focus = Image.new('RGBA', (64,64), (38,121,126,44))
d = ImageDraw.Draw(focus)
d.rectangle((1,1,62,62), outline=CYAN, width=2)
for x in (4,59):
    for y in (4,59):
        d.rectangle((x-2,y-2,x+2,y+2), fill=TEXT)
save('ui_slot_focus', focus)
# The map's frame draws after the map itself: leave the center transparent.
map_frame = Image.new('RGBA', (256,256))
ImageDraw.Draw(map_frame).rectangle((0,0,255,255), outline=EDGE)
save('field_map', map_frame)

button('ui_tab')
button('ui_close', 'close', (24,24))
# PDA buttons and frame use the same grayscale/red palette as the inventory.
CYAN = (229, 38, 47, 255)
EDGE = (34, 34, 38, 255)
TEXT = (232, 232, 234, 255)
states = {
    'e': ((11, 11, 13), (11, 11, 13), EDGE, (85, 85, 92, 255)),
    'h': ((24, 24, 28), (24, 24, 28), (85, 85, 92, 255), TEXT),
    't': ((39, 14, 17), (39, 14, 17), CYAN, CYAN),
    'd': ((9, 9, 11), (9, 9, 11), EDGE, (85, 85, 92, 255)),
}
pda = Image.new('RGBA', (512, 384), (0, 0, 0, 255))
ImageDraw.Draw(pda).rectangle((0, 0, 511, 383), outline=EDGE)
save('ui_pda', pda)
button('pda_tab')
button('pda_close', 'close', (24, 24))
ImageDraw.Draw(map_frame).rectangle((0, 0, 255, 255), outline=EDGE)
save('field_map', map_frame)
button('field_check', size=(128,24))
button('field_focus', 'center', (24,24))
for i, icon in enumerate(('legend','up','plus','left','center','right','minus','down','reset')):
    button(f'field_nav_{i}', icon, (24,24))

# CUIFrameWindow batches all nine pieces with one shader. Use a single atlas.
atlas = Image.new('RGBA', (32,32))
layout = [('lt', 0, 0), ('t', 10, 0), ('rt', 20, 0),
          ('l', 0, 10), ('back', 10, 10), ('r', 20, 10),
          ('lb', 0, 20), ('b', 10, 20), ('rb', 20, 20)]
lines = ['<w>', '    <file name="ui\\\\modeix_field_frame_atlas">']
for suffix, x, y in layout:
    im = Image.new('RGBA', (10,10), (11,11,13,246))
    draw = ImageDraw.Draw(im)
    for edge, coords in {'l':(1,0,1,9),'r':(8,0,8,9),'t':(0,1,9,1),'b':(0,8,9,8)}.items():
        if suffix != 'back' and edge in suffix:
            draw.line(coords, fill=EDGE if edge != 't' else CYAN)
    atlas.paste(im, (x,y))
    lines.append(f'        <texture id="modeix_field_frame_{suffix}" x="{x+1}" y="{y+1}" width="8" height="8"/>')
save('field_frame_atlas', atlas)
desc = OUT.parents[1] / 'configs/ui/textures_descr/modeix_field_frame.xml'
desc.write_text('\n'.join(lines + ['    </file>', '</w>', '']), encoding='utf-8')

# Inventory-only palette: keep the PDA and legacy shared assets unchanged.
for name, color in [('black', (0, 0, 0, 255)), ('rule', (34, 34, 38, 255)),
                    ('accent', (229, 38, 47, 255))]:
    save(f'inventory_{name}', Image.new('RGBA', (4, 4), color))
for name, border, fill in [('card', (34, 34, 38, 255), (11, 11, 13, 255)),
                           ('focus', (229, 38, 47, 255), (0, 0, 0, 0))]:
    image = Image.new('RGBA', (128, 64), fill)
    ImageDraw.Draw(image).rectangle((0, 0, 127, 63), outline=border)
    save(f'inventory_{name}', image)

# Empty equipment silhouettes are separate from the actual inventory icons.
# Coordinates are authored on a 32-unit square and rasterized at 4x.
SLOT_PATHS = {
    'knife': [[(4,27),(12,19),(16,20),(26,10),(29,3),(22,7),(10,18),(12,19)], [(8,15),(17,24)]],
    'pistol': [[(3,11),(28,11),(28,16),(17,16),(13,25),(7,25),(10,16),(3,16),(3,11)]],
    'primary': [[(2,14),(9,14),(12,11),(29,11),(29,15),(18,15),(15,20),(11,20),(12,16),(8,16),(4,21),(2,21),(2,14)]],
    'secondary': [[(2,14),(11,14),(13,11),(29,11),(29,15),(18,15),(14,21),(10,21),(11,16),(8,16),(4,21),(2,21),(2,14)], [(12,7),(21,7),(21,11)]],
    'binoculars': [[(14,11),(8,10),(4,14),(3,23),(12,23),(14,18),(18,18),(20,23),(29,23),(28,14),(24,10),(18,11),(14,11)], [(14,11),(14,18)], [(18,11),(18,18)]],
    'outfit': [[(12,5),(16,9),(20,5),(27,9),(30,19),(24,21),(22,16),(22,28),(10,28),(10,16),(8,21),(2,19),(5,9),(12,5)]],
    'detector': [[(9,10),(24,10),(24,28),(9,28),(9,10)], [(20,10),(20,4)], [(12,14),(21,14),(21,21),(12,21),(12,14)]],
    'helmet': [[(5,23),(5,16),(7,11),(11,8),(21,8),(25,11),(27,16),(27,23),(5,23)], [(5,19),(27,19)]],
}
for name, paths in SLOT_PATHS.items():
    image = Image.new('RGBA', (128, 128))
    draw = ImageDraw.Draw(image)
    for points in paths:
        draw.line([(4*x, 4*y) for x, y in points], fill=(85, 85, 92, 255), width=6, joint='curve')
    save(f'inventory_icon_{name}', image)

# Four horizontal states consumed by CUICellContainer::GetTexUVLT.
grid = Image.new('RGBA', (256, 64))
draw = ImageDraw.Draw(grid)
for i, border in enumerate(((34, 34, 38, 255), (229, 38, 47, 255),
                            (125, 49, 54, 255), (141, 141, 147, 255))):
    draw.rectangle((64*i, 0, 64*i+63, 63), fill=(11, 11, 13, 255), outline=border)
save('inventory_grid', grid)

segments = Image.new('RGBA', (160, 16))
draw = ImageDraw.Draw(segments)
for i in range(10):
    draw.rectangle((16*i, 1, 16*i+12, 14), fill=(255, 255, 255, 255))
save('inventory_segments', segments)

for state, color in [('e', (229, 38, 47, 255)), ('t', (165, 24, 31, 255)),
                     ('h', (246, 73, 81, 255)), ('d', (42, 36, 40, 255))]:
    save(f'inventory_exit_{state}', Image.new('RGBA', (8, 8), color))

quick_icon = Image.new('RGBA', (64, 64))
draw = ImageDraw.Draw(quick_icon)
draw.line([(17, 32), (47, 32)], fill=(85, 85, 92, 255), width=4)
draw.line([(32, 17), (32, 47)], fill=(85, 85, 92, 255), width=4)
save('inventory_icon_quick', quick_icon)

silhouette = Image.new('RGBA', (256, 256))
draw = ImageDraw.Draw(silhouette)
draw.ellipse((25, 226, 231, 246), outline=(128, 32, 40, 255), width=2)
draw.polygon([(127, 16), (113, 23), (104, 35), (104, 61), (81, 78),
              (72, 135), (91, 139), (101, 102), (101, 147), (94, 234),
              (116, 234), (128, 160), (139, 234), (162, 234), (155, 147),
              (155, 102), (165, 139), (184, 135), (175, 78), (152, 61),
              (152, 35), (143, 23)], fill=(43, 43, 48, 255))
save('inventory_silhouette', silhouette)

for name, fill, stroke in [('belt', (11, 11, 13, 255), (85, 85, 92, 255)),
                           ('belt_locked', (6, 6, 8, 255), (39, 39, 44, 255))]:
    image = Image.new('RGBA', (64, 64), fill)
    draw = ImageDraw.Draw(image)
    draw.rectangle((0, 0, 63, 63), outline=(34, 34, 38, 255))
    draw.line([(32, 18), (45, 30), (32, 47), (19, 30), (32, 18)], fill=stroke, width=2)
    draw.line([(19, 30), (45, 30)], fill=stroke, width=2)
    save(f'inventory_{name}', image)
lock = Image.new('RGBA', (64, 64))
draw = ImageDraw.Draw(lock)
draw.arc((18, 8, 46, 41), 180, 360, fill=(141, 141, 147, 255), width=5)
draw.rectangle((13, 28, 51, 52), outline=(141, 141, 147, 255), width=5)
save('inventory_lock', lock)
