"""Verify Sandwitch application images built by IR/ir_build.sh (ELF, HEX, BIN)."""
from pathlib import Path
import argparse
import struct
import subprocess
import tempfile

BASE, IR_START = 0x0800A000, 0x08070000
RAM, RAM_END = 0x20000000, 0x20010000


def check(ok, error):
    if not ok:
        raise ValueError(error)


def verify(directory):
    elf, hex_file, binary = (directory / ('fw.' + ext) for ext in ('elf', 'hex', 'bin'))
    image = binary.read_bytes()
    check(8 <= len(image) <= IR_START - BASE, 'Invalid application size')
    stack, reset = struct.unpack_from('<II', image)
    check(stack == RAM_END and reset & 1 and BASE <= reset < BASE + len(image),
          'Invalid initial MSP or reset vector')
    # objcopy checks record checksums. Compare addresses as well, since raw
    # binary data alone cannot distinguish a misplaced application.
    with tempfile.TemporaryDirectory() as temp:
        for src in (elf, hex_file):
            dst = Path(temp) / 'image.bin'
            fmt = 'ihex' if src == hex_file else 'elf32-littlearm'
            subprocess.run(['arm-none-eabi-objcopy', '-I', fmt, '-O', 'binary', src, dst], check=True)
            check(image == dst.read_bytes(), f'Inconsistent {src.name}')
    high, offset, eof = 0, 0, False
    for number, line in enumerate(hex_file.read_bytes().splitlines(), 1):
        err = f'Bad Intel HEX record at line {number}'
        check(not eof and line.startswith(b':'), err)
        record = bytes.fromhex(line[1:].decode('ascii'))
        check(len(record) >= 5 and len(record) == record[0]+5 and
              len(line) == 1+2*len(record) and sum(record)%256 == 0, err)
        length, addr, kind = struct.unpack_from('>BHB', record)
        payload = int.from_bytes(record[4:-1], 'big')
        if kind == 4:
            check(length == 2 and not addr, err)
            high = payload << 16
        elif kind == 0:
            pos = high + addr - BASE
            # ELF can pad before 8-byte aligned .rodata. HEX skips padding.
            check(offset <= pos <= offset+7 and (offset or pos == 0) and
                  not any(image[offset:pos]) and addr+length <= 65536, err)
            check(image[pos:pos+length] == record[4:-1], err)
            offset = pos + length
        elif kind == 5:
            check(not addr and length == 4 and payload == reset, err)
        elif kind == 1:
            check(not addr and not length, err)
            eof = True
        else:
            raise ValueError(err)
    check(eof and offset == len(image), 'Incomplete HEX')
    sections = subprocess.check_output(['arm-none-eabi-size', '-A', elf], text=True)
    layout = {}
    for line in sections.splitlines():
        if line.startswith('.'):
            name, size, addr = line.split()
            layout[name] = (int(addr), int(size))
    check(layout['.isr_vector'][0] == BASE and layout['.data'][0] == RAM, 'Bad linker origin')
    end = max(a+n for a,n in layout.values() if RAM <= a < RAM_END)
    check(end <= RAM_END and sum(layout['._user_heap_stack']) == end, 'Bad stack/heap layout')
    symbols = subprocess.check_output(['arm-none-eabi-nm', '-S', elf], text=True)
    config = [line.split() for line in symbols.splitlines() if line.endswith(' Const')]
    check(len(config) == 1 and int(config[0][1],16) == 12248, 'Configuration size changed')
    print(f'ELF, HEX, BIN OK. Application [{BASE:#010x}, {BASE+len(image):#010x})')
    print(f'FLASH {len(image)} B used, {IR_START-BASE-len(image)} B free')
    print(f'RAM {end-RAM} B incl. heap/stack reservation, {RAM_END-end} B free (link time)')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('directory', type=Path, help='output directory of IR/ir_build.sh')
    verify(parser.parse_args().directory)
