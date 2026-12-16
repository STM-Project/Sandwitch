"""Regenerate the embedded asset."""
from pathlib import Path
import json

root = Path(__file__).parent
js = (root / 'ir_ui.js').read_text(encoding='utf8')
(root / 'ir_ui.inc').write_text(''.join(json.dumps(line, ensure_ascii=False) + '\n'
                                        for line in js.splitlines(True)), encoding='utf8')

html = (root / 'ir_ac.html').read_text(encoding='utf8')
(root / 'ir_ac.inc').write_text(''.join(json.dumps(line, ensure_ascii=False) + '\n'
                                        for line in html.splitlines(True)), encoding='utf8')
