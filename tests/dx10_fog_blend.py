from pathlib import Path

root = Path(__file__).resolve().parents[1]
shader = (root / 'gamedata/shaders/d3d11/combine_1.ps.hlsl').read_text()
combine = (root / 'src/Layers/xrRenderPC_R4/blender_combine.cpp').read_text()
binding = (root / 'src/Layers/xrRenderPC_R4/r4_rendertarget_phase_combine.cpp').read_text()
assert 'D3DBLEND_INVSRCALPHA, D3DBLEND_SRCALPHA' in combine
assert 'RFeatureLevel < D3D_FEATURE_LEVEL_11_0 && ps_r4_atmosphere_fog' in binding
assert '(coverage - skyBlend) / max(1.0f - skyBlend, 1e-7f)' in shader

def smooth(x):
    x = min(1., max(0., x))
    return x * x * (3. - 2. * x)

prev_scene, prev_sky = 1., 0.
for i in range(1001):
    t = i / 1000
    coverage, sky = smooth(t), smooth((t - .65) / .35)
    weather = min(1., max(0., (coverage - sky) / max(1. - sky, 1e-7)))
    scene = (1. - weather) * (1. - sky)
    assert abs(scene - (1. - coverage)) < 1e-7
    assert scene <= prev_scene + 1e-12 and sky >= prev_sky
    assert abs(scene + weather * (1. - sky) + sky - 1.) < 1e-12
    prev_scene, prev_sky = scene, sky
assert prev_scene == 0. and prev_sky == 1.
print('DX10 fog: monotonic geometry/sky weights, normalized blend and endpoints')
