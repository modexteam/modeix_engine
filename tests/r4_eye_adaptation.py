"""CPU checks for the SM4 temporal exposure equation; not a shader/GPU test."""
from math import exp, log2


def update(previous, target, dt):
    previous, target = (log2(min(8, max(1 / 8, x))) for x in (previous, target))
    k = .8 if target > previous else 3
    return 2 ** (previous + (target - previous) * (1 - exp(-k * min(.25, max(0, dt)))))


def after_second(previous, target, fps):
    for _ in range(fps):
        previous = update(previous, target, 1 / fps)
    return previous


for start, target in [(1, 4), (4, 1)]:
    a = after_second(start, target, 30)
    assert min(start, target) < a < max(start, target)
    assert abs(a - after_second(start, target, 144)) < 1e-12
assert 1 - log2(update(4, 1, .1)) / 2 > log2(update(1, 4, .1)) / 2
assert update(2, 500, 0) == 2
assert 1 / 8 <= update(1, 0, 10) <= 1
