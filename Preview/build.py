"""Build an offline playtest from the UE sector grid. No external packages."""
import json, re, sys
from pathlib import Path
root = Path(__file__).resolve().parents[1]
rows = re.findall(r'^\s*"([#.A-Za-z]+)"', (root/'Source/PROJECT_ZERO/ZeroLayout.h').read_text(), re.M)
if len(rows)!=13 or not all(len(row)==23 for row in rows):
    raise ValueError("Unexpected map dimensions")
page = (root/'Preview/template.html').read_text(encoding='utf8')
Path(sys.argv[1] if len(sys.argv)>1 else 'Zero-Playtest.html').write_text(
    page.replace('/*SECTOR*/[]',json.dumps(rows)),encoding='utf8')
