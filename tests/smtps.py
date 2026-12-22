"""Offline handshake, fragmented replies, AUTH, DATA and error cases. Run from repository root."""
import ctypes as c, os, ssl, struct, subprocess, tempfile
from pathlib import Path
os.environ['TZ']='Europe/Warsaw'
def run(command):
    subprocess.run(command,shell=True,cwd=d,check=True)
tmp=tempfile.TemporaryDirectory()
d=Path(tmp.name)
root=Path.cwd()
run(f'tar xf {root}/TLS/bearssl-0.6.tar.xz --strip-components=1')
run('make -s -j4 build/brssl build/libbearssl.a')
run(f'python3 {root}/TLS/stack.py .')
run('gcc -fPIC -fno-strict-aliasing -Os -Iinc -Isrc -c src/rsa/rsa_i31_pub.c src/ec/ecdsa_i31_vrfy_raw.c src/ec/ec_prime_i31.c')
for name in ['ca','smtp.test']:
    run(f'openssl ecparam -name prime256v1 -genkey -noout -out {name}.key')
run('openssl req -new -x509 -key ca.key -subj /CN=CA -out ca.pem -days 2 -addext basicConstraints=critical,CA:TRUE')
run('openssl req -new -key smtp.test.key -subj /CN=smtp.test -out req')
run('openssl x509 -req -in req -CA ca.pem -CAkey ca.key -CAcreateserial -out cert -days 1')
run('openssl genrsa -out root.key 4096')
run('openssl req -new -x509 -key root.key -subj /CN=RSA -out root.pem -days 2 -addext basicConstraints=critical,CA:TRUE')
run('openssl genrsa -out rsa.key 2048')
run('openssl req -new -key rsa.key -subj /CN=smtp.test -out req')
run('openssl x509 -req -in req -CA root.pem -CAkey root.key -CAcreateserial -out rsa -days 1')
run("build/brssl ta ca.pem root.pem | sed 's/ TAs\\[/ roots[/' >roots.h")
(d/'seed.inc').write_text('1')
(d/'smtps.inc').write_bytes(Path('TLS/smtps.inc').read_bytes())
h=Path('Inc/eth.h').read_text('latin1')
eth=Path('Src/eth.c').read_text('latin1')
start=eth.index('uint16_t netChecksum_udp_tcp(')
(d/'tcp.h').write_text(h[h.index('struct  __attribute__ ((packed)) netIpHeader\n'):h.index('} tcpip_hdr;')+12]+eth[start:eth.index('\n}',start)+2])
run(f'gcc -Os -shared -fPIC -I. -Iinc -I{root}/TLS -I{root}/Inc {root}/tests/smtps_host.c *.o build/libbearssl.a -lcrypto -o mock.so')
lib=c.CDLL(str(d/'mock.so'))
log=(c.c_char*512).in_dll(lib,'smtps_log')
busy=c.c_int.in_dll(lib,'smtps_busy')
def session(host=b'smtp.test',deny=False,report=False,rsa=False,event=None):
    ctx=ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    if rsa:ctx.load_cert_chain(d/'rsa',d/'rsa.key')
    else:ctx.load_cert_chain(d/'cert',d/'smtp.test.key')
    dropped=None
    ctx.set_ciphers('ECDHE-ECDSA-AES128-GCM-SHA256:ECDHE-RSA-AES128-GCM-SHA256')
    rx,tx=ssl.MemoryBIO(),ssl.MemoryBIO()
    server=ctx.wrap_bio(rx,tx,server_side=True)
    if event is not None:
        # A slot contains at most 999 text bytes and a NUL. The adjacent slot
        # must never be treated as part of this message.
        c.c_int.in_dll(lib,'wysylka_mail').value=1
        (c.c_char*1000).in_dll(lib,'b_mail').raw=event.ljust(1000,b'\0')
    assert lib.begin(host,b'Zdarzenie' if event is not None else b'Raport' if report else b'Test')
    pkt=c.create_string_buffer(1500)
    seq=100; connected=False; data=b''; incoming=b''; i=0
    steps=[(b'EHLO sandwitch',b'250-test\r\n250 AUTH LOGIN'),(b'AUTH LOGIN',b'334 login'),
           (b'bG9naW5AdGVzdA==',b'334 password'),(b'c2VjcmV0',b'535 denied' if deny else b'235 ok'),
           (b'MAIL FROM:<login@test>',b'250 ok'),(b'RCPT TO:<to@test>',b'250 ok'),(b'DATA',b'354 go'),
           (b'.',b'250 accepted'),(b'QUIT',b'221 bye')]
    for _ in range(5000):
        if not busy.value:break
        n=lib.poll_wire(pkt)
        if n:
            sent=struct.unpack_from('!I',pkt.raw,4)[0]
            if pkt.raw[13]==2:
                ack=sent+1
                seq=lib.receive(seq,ack,18,b'',0)
            elif n>20:
                assert sent==ack
                if dropped is None:
                    dropped=pkt.raw[:n]
                    continue
                if dropped:
                    assert pkt.raw[:n]==dropped
                    dropped=False
                rx.write(pkt.raw[20:n])
                ack+=n-20
                lib.receive(seq,ack,16,b'',0)
        if not busy.value:break
        try:
            if not connected:
                server.do_handshake();connected=True
                server.write(b'220 hello\r\n')
            data+=server.read(2048)
        except ssl.SSLWantReadError:pass
        except ssl.SSLError:
            if host==b'smtp.test':raise
        if data.endswith(b'\r\n') and (i!=7 or data.endswith(b'\r\n.\r\n')):
            want,reply=steps[i]
            if i==7:
                body=event if event is not None else b'A'*1660 if report else b'E-mail testowy'
                assert body in data and b'neighbor' not in data
            assert data.endswith(want+b'\r\n'),data
            server.write(reply[:2]);server.write(reply[2:]+b'\r\n');data=b'';i+=1
        incoming+=tx.read()
        if incoming and busy.value:
            part=incoming[:83]
            nxt=lib.receive(seq,ack,24,part,len(part))
            if not busy.value:break
            assert seq<=nxt<=seq+len(part)
            incoming=incoming[nxt-seq:];seq=nxt
    print(log.value.split(b'\r\n\r\n')[1].decode().strip())
    lib.check_released()
    c.c_int.in_dll(lib,'wysylka_mail').value=0
    assert not busy.value and b'secret' not in log.value and b'c2VjcmV0' not in log.value
    if host!=b'smtp.test':assert b'BearSSL nazwa serwera 56' in log.value and not i
    elif deny:assert b'Haslo 535' in log.value and i==4
    elif event and len(event)==1000:assert b'Za dlugi fragment' in log.value and i==7
    else:assert b'Przyjeto 250' in log.value and i==9
lib.check_shared_page()
session()
session(deny=True)
session(b'other.test')
session(report=True)
session(event=b'\r\nTemperatura Powyzej 25.0\r\nWilgotnosc Powyzej 70%')
assert c.c_uint.in_dll(lib,'acceptedEvents').value==1
assert b'SMTPS Zdarzenie, odbiorca 1' in log.value
session(event=b'B'*999)
session(event=b'C'*1000)
session(rsa=True)
assert not lib.begin(b'invalid..name',b'Test')
assert not busy.value
c.c_uint.in_dll(lib,'now').value=0xfffff000
assert lib.begin(b'smtp.test',b'Test')
pkt=c.create_string_buffer(1500)
for _ in range(3100):lib.poll_wire(pkt)
assert not busy.value and b'Timeout TCP' in log.value
lib.check_released()
print('SMTPS offline OK')

# Exercise both TLS connections used by Google ContentService.
def google_exchange(host, response):
    run(f'openssl req -new -key smtp.test.key -subj /CN={host} -out req')
    run('openssl x509 -req -in req -CA ca.pem -CAkey ca.key -CAcreateserial -out cert -days 1')
    ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    ctx.load_cert_chain(d/'cert', d/'smtp.test.key')
    rx, tx = ssl.MemoryBIO(), ssl.MemoryBIO()
    server = ctx.wrap_bio(rx, tx, server_side=True)
    pkt = c.create_string_buffer(1500)
    seq, incoming, data = 100, b'', b''
    replied = False
    for _ in range(500):
        n = lib.poll_wire(pkt)
        if not busy.value:
            break
        if n:
            sent = struct.unpack_from('!I',pkt.raw,4)[0]
            assert pkt.raw[2:4] == b'\x01\xbb'
            if pkt.raw[13]==2:
                ack = sent+1
                seq = lib.receive(seq,ack,18,b'',0)
            elif n>20:
                assert sent==ack
                rx.write(pkt.raw[20:n])
                ack+=n-20
                lib.receive(seq,ack,16,b'',0)
        try:
            server.do_handshake()
            data+=server.read(2048)
        except ssl.SSLWantReadError:
            pass
        if data and not replied and b'\r\n\r\n' in data:
            headers, body = data.split(b'\r\n\r\n', 1)
            lengths = [int(line.split(b':',1)[1]) for line in headers.split(b'\r\n')
                       if line.lower().startswith(b'content-length:')]
            if len(body) >= (lengths[0] if lengths else 0):
                reply=response(data)
                server.write(reply[:15])
                server.write(reply[15:])
                replied=True
        incoming+=tx.read()
        if incoming:
            part=incoming[:83]
            nxt=lib.receive(seq,ack,24,part,len(part))
            incoming=incoming[nxt-seq:]
            seq=nxt
        if replied and not incoming:
            for i in range(4):
                lib.poll_wire(pkt)
            break
    assert replied

def post(data):
    global nonce
    assert data.startswith(b'POST /macros/s/test/exec ')
    assert b'device=dev&temperature10=215&relayAck=0&nonce=' in data
    nonce=data.split(b'nonce=')[1]
    assert len(nonce)==32
    return b'HTTP/1.1 302 Found\r\nLocation: https://script.googleusercontent.com/macros/echo?abc\r\n\r\n'

def redirect(data):
    assert data.startswith(b'GET /macros/echo?abc ') and b'token' not in data
    return (b'HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n2e\r\nSTM32CLOUD1:'
            +nonce+b':1\r\n0\r\n\r\n')

for stale in (True,False):
    lib.start_cloud()
    google_exchange('script.google.com',post)
    lib.follow_google()
    if stale:
        nonce=b'x'*32
    google_exchange('script.googleusercontent.com',redirect)
    assert not busy.value and lib.cloud_state()==int(not stale)
lib.check_google_panel()

def panel_post(data):
    global nonce
    headers, body = data.split(b'\r\n\r\n', 1)
    assert b'&v=2&ack=0&result=0&failed=0&next=1&full=1&batch=1&rows=' in body
    rows = body.split(b'&rows=',1)[1]
    assert len(rows)==33*192
    assert [int(rows[start:start+192].split(b',',1)[0]) for start in range(0,len(rows),192)] == list(range(1,34))
    nonce = body.split(b'&nonce=')[1].split(b'&')[0]
    assert len(nonce) == 32
    assert int(headers.split(b'Content-Length: ')[1].split(b'\r\n')[0]) == len(body)
    return b'HTTP/1.1 302 Found\r\nLocation: https://script.googleusercontent.com/macros/echo?abc\r\n\r\n'

def panel_redirect(data):
    assert data.startswith(b'GET /macros/echo?abc ') and b'token' not in data
    entries = [b'42,1,28,1'] + [
        b'42,4,%d,127,86400,3600,7200,10800,14400,18000,19800,21600' % port
        for port in range(29,33)]
    body = b'STM32CLOUD2:' + nonce + b':B;' + b';'.join(entries)
    assert len(body) > 128
    return b'HTTP/1.1 200 OK\r\nContent-Length: %d\r\n\r\n' % len(body) + body

lib.start_cloud_mode(7)
lib.prepare_tls_batch()
google_exchange('script.google.com', panel_post)
lib.follow_google()
google_exchange('script.googleusercontent.com', panel_redirect)
assert not busy.value and lib.cloud_state()==1 and lib.cloud_ack()
lib.check_tls_batch()
print('Google DNS, TLS, POST, redirect, nonce and GPIO OK')
