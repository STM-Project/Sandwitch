"""Relocate large BearSSL temporaries into the unused end of the current ENC packet.

The single client runs synchronously on the main thread. Frames admitted to
TLS end before byte 640. RSA and EC never overlap. The EC call chain can
have three live arrays, so each has a distinct range. No arithmetic changes.
"""
from pathlib import Path
import sys,re
src=Path(sys.argv[1])/'src'
def relocate(file,start,end,offset,limit,names):
    path=src/file
    s=path.read_text()
    a=s.index(start)
    b=s.index(end,a)+len(end) if end else a+len(start)
    stop=s.index('\n}',b)
    fields=s[a:b]
    decl=f'''/* Sandwitch: scratch storage during LAN TLS only. */
    extern unsigned char Operation_DATA_SRAM[];
    struct scratch {{ {fields} }};
    _Static_assert(sizeof(struct scratch) <= {limit-offset}, "TLS scratch overflow");
    struct scratch *work = (void *)(Operation_DATA_SRAM + {offset});'''
    body=re.sub(r'/\*.*?\*/|(?<![.>])\b('+'|'.join(names.split())+r')\b',
                lambda m: 'work->'+m[1] if m[1] else m[0],s[b:stop],flags=re.S)
    path.write_text(s[:a]+decl+body+s[stop:])
relocate('rsa/rsa_i31_pub.c','uint32_t tmp[1 + TLEN];','',640,2900,'tmp')
relocate('ec/ecdsa_i31_vrfy_raw.c','uint32_t n[I31_LEN],','unsigned char eU[POINT_LEN];',640,1312,'n r s t1 t2 tx ty eU')
relocate('ec/ec_prime_i31.c','uint32_t t[13][I31_LEN];','',1312,2320,'t')
relocate('ec/ec_prime_i31.c','jacobian P2, P3, Q, T, U;','',2320,3500,'P2 P3 Q T U')
