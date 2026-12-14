"""Generate the cached chart script for http.h. Bump HTTP_UI_VERSION on changes."""
import json
from pathlib import Path

tools = Path(__file__).resolve().parent
js = (tools / 'plots.js').read_text(encoding='utf8')
(tools.parent / 'Inc' / 'plots_ui.inc').write_text(
    ''.join(json.dumps(line) + '\n' for line in js.splitlines(True)), encoding='ascii')
