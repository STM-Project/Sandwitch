"""Regenerate the embedded asset. Bump IR_SCRIPT after changing ir_ui.js."""
from pathlib import Path
import json

root = Path(__file__).parent
js = (root / 'ir_ui.js').read_text(encoding='utf8')
(root / 'ir_ui.inc').write_text(''.join(json.dumps(line, ensure_ascii=False) + '\n'
                                        for line in js.splitlines(True)), encoding='utf8')
