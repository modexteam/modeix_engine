"""Check integration and numerical invariants of the R4 filmic resolve."""
import re
from pathlib import Path
from xml.etree import ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
SHADERS = ROOT / 'gamedata/shaders/d3d11'
source = (SHADERS / 'neutral_filmic.hlsli').read_text()
knee = float(re.search(r'const float knee = ([0-9.]+)f;', source)[1])
headroom = 1 - knee


def shoulder(peak):
    if peak <= knee:
        return peak
    return 1 - headroom * (headroom / (peak - knee + headroom))


assert shoulder(0) == 0
assert shoulder(0.18) == 0.18
assert abs(shoulder(knee + 1e-6) - knee - 1e-6) < 1e-10
levels = [shoulder(i / 16) for i in range(65536)]
assert all(a < b < 1 for a, b in zip(levels, levels[1:]))

combine = (SHADERS / 'combine_2.ps.hlsl').read_text()
assert '#include "neutral_filmic.hlsli"' in combine
assert 'uniform float4 modeix_hdr_options;' in combine
assert 'modeix_neutral_filmic(Color * Scale + glare)' in combine
assert 'combine_bloom(tonemap(Color, Scale), Bloom)' in combine
resolve = (ROOT / 'src/Layers/xrRenderPC_R4/r4_rendertarget_phase_combine.cpp').read_text()
assert 'RCache.set_c("modeix_hdr_options", !_menu_pp ? ps_r4_exposure_ev : 0.f,' in resolve
for locale in ('eng', 'rus'):
    resource = ROOT / f'gamedata/configs/text/{locale}/st_modeix_hdr.xml'
    assert {node.get('id') for node in ET.parse(resource).getroot()} == {
        'st_modeix_hdr', 'st_modeix_neutral_filmic', 'st_modeix_exposure_ev'
    }
print('R4 HDR resolve wiring, localisation and filmic shoulder invariants OK')
