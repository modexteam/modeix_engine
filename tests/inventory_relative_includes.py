from pathlib import Path
import re

ui = Path(__file__).resolve().parents[1] / 'src/xrGame/ui'
missing = []
for source in sorted(ui.glob('UIActorMenu*.cpp')):
    for include in re.findall(rb'^\s*#\s*include\s*"(\.\.[^"]+)"', source.read_bytes(), re.M):
        path = include.decode('ascii').replace('\\', '/')
        if not (source.parent / path).is_file():
            missing.append(f'{source.name}: {path}')
if missing:
    raise SystemExit('\n'.join(missing))
