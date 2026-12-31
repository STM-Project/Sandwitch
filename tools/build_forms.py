"""Rebuild cached browser templates after editing http.h. Bump HTTP_UI_VERSION too."""
import ast
import base64
from zopfli.gzip import compress
import json
import re
from pathlib import Path

inc = Path(__file__).resolve().parents[1] / 'Inc'
source = (inc/'http.h').read_bytes() + b'\n' + Path(__file__).with_name('output_forms.inc').read_bytes()
source = re.sub(r'\\[ \t]*\r?\n', '', source.decode('latin1'))
templates = {}
for key, value in re.findall(r'static const char (Http\w+)\[\]\s*=\s*("(?:[^"\\]|\\.)*")\s*;', source):
    if key not in templates or key == 'HttpRejestr':
        templates[key] = ast.literal_eval(value.replace(r"\<", "<").replace(r"\;", ";"))

names = """HttpRotSettings HttpUstawIP HttpStrWWW HttpUstawWifiAP HttpCzas HttpEkr HttpRejestr
HttpUstawGSM HttpKomendyGSM HttpLora HttpCzujki HttpWeCyfr HttpWeEOL HttpWyCyfr
HttpTimer HttpTermost HttpEtr Http_zapisz Http_zapisz_przeszuk Http_zapisz_przeszuk_ENC""".split()
forms = {key: templates[key] for key in names + ['HttpScriptLogic_'+str(i) for i in range(1,5)]}
packed = compress(json.dumps(forms).encode())
data = '#ifdef FORM\n' + ''.join('FORM('+k+')\n' for k in names if k not in ('HttpTimer', 'HttpTermost'))
data += '#else\n"' + base64.b64encode(packed).decode() + '"\n#endif\n'
(inc/'forms_data.inc').write_text(data, encoding='ascii')
js = Path(__file__).with_name('forms.js').read_text(encoding='ascii')
code = ''.join(json.dumps(line)+'\n' for line in js.splitlines(True))
(inc/'forms_ui.inc').write_text(code.replace('PACKED_FORMS', '"\n#include "forms_data.inc"\n"'), encoding='ascii')
