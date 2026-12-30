"""Pack the original TFT rows for the four fonts used by Sandwitch."""
from collections import Counter
from itertools import groupby
from pathlib import Path
import re

directory = Path(__file__).resolve().parents[1] / 'Src/st7735'
target = directory / 'font_rows.inc'


def generate():
    data = (directory / 'fonts.h').read_text('latin1')
    lines = ['// Generated from fonts.h by tools/build_fonts.py. Do not edit.']

    def array(name, items, bits=16):
        lines.append(f'static const uint{bits}_t {name}[] = {{')
        for i in range(0, len(items), 12):
            lines.append('    ' + ','.join(f'0x{x:0{bits//4}x}' for x in items[i:i+12]) + ',')
        lines.append('};')

    small, large, offsets, runs = {}, {}, [], []
    for width, height in ((7, 10), (11, 18), (16, 26), (32, 64)):
        raw = data.split(f'Font{width}x{height}', 1)[1].split('};', 1)[0]
        rows = [int(x, 16) for x in re.findall(r'0x[0-9a-fA-F]+', re.sub('//.*', '', raw))]
        if width == 32:
            rows = [int.from_bytes(bytes(rows[i:i+4]), 'big') for i in range(0, len(rows), 4)]
        assert len(rows) == height * (32 if width == 32 else 95)
        table = large if width == 32 else small
        for start in range(0, len(rows), height):
            offsets.append(len(runs))
            for row, repeat in groupby(rows[start:start+height]):
                index = table.setdefault(row, len(table))
                count = len(list(repeat))
                assert index < 512 and count < 128
                runs.append((count << 9) | index)
    # One byte for frequent runs, two for short literals, three for the rest.
    common = [v for v, _ in Counter(runs).most_common(223)]
    codes = {v: i for i, v in enumerate(common)}
    packed, positions = [], []
    for v in runs:
        positions.append(len(packed))
        if v in codes:
            packed.append(codes[v])
        elif v < 8192:
            packed.extend((223 + (v >> 8), v & 255))
        else:
            packed.extend((255, v >> 8, v & 255))
    assert len(packed) < 65536
    array('glyphStart', [positions[i] for i in offsets])
    array('commonRuns', common)
    array('glyphRun', packed, 8)
    array('smallRow', list(small))
    array('largeRow', list(large), 32)
    return '\n'.join(lines)+'\n'


if __name__ == '__main__':
    target.write_text(generate())
