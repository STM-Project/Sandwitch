"""Offline handshake, fragmented replies, AUTH, DATA and error cases. Run from repository root."""
import ctypes as c, json, os, ssl, struct, subprocess, tempfile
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
lib.check_tls_arp()
print('SMTPS offline OK, ARP resolution and SYN retries OK')

# Exercise the Firebase sign-in, command and telemetry exchanges.
def firebase_exchange(host, *responses, next_cycles=(), close_idle=False):
    run(f'openssl req -new -key smtp.test.key -subj /CN={host} -out req')
    run('openssl x509 -req -in req -CA ca.pem -CAkey ca.key -CAcreateserial -out cert -days 1')
    ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    ctx.load_cert_chain(d/'cert', d/'smtp.test.key')
    rx, tx = ssl.MemoryBIO(), ssl.MemoryBIO()
    server = ctx.wrap_bio(rx, tx, server_side=True)
    pkt = c.create_string_buffer(1500)
    seq, incoming, data = 100, b'', b''
    replied = 0
    connections = 0
    for _ in range(500):
        n = lib.poll_wire(pkt)
        if not busy.value:
            break
        if n:
            sent = struct.unpack_from('!I',pkt.raw,4)[0]
            assert pkt.raw[2:4] == b'\x01\xbb'
            if pkt.raw[13]==2:
                connections += 1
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
        if data and replied < len(responses) and b'\r\n\r\n' in data:
            headers, body = data.split(b'\r\n\r\n', 1)
            lengths = [int(line.split(b':',1)[1]) for line in headers.split(b'\r\n')
                       if line.lower().startswith(b'content-length:')]
            if len(body) >= (lengths[0] if lengths else 0):
                reply=responses[replied](data)
                data=b''
                server.write(reply[:15])
                server.write(reply[15:])
                replied+=1
        incoming+=tx.read()
        if incoming:
            part=incoming[:83]
            nxt=lib.receive(seq,ack,24,part,len(part))
            incoming=incoming[nxt-seq:]
            seq=nxt
        if replied and not incoming and (replied in next_cycles or replied == len(responses)):
            for i in range(4):
                lib.poll_wire(pkt)
            if replied == len(responses):
                if close_idle:
                    assert busy.value
                    lib.receive(seq,ack,17,b'',0)
                    assert not busy.value
                break
            lib.next_firebase_cycle()
            next_cycles=tuple(index for index in next_cycles if index != replied)
    assert replied == len(responses)
    assert connections == 1

def http_reply(status, body=b''):
    return b'HTTP/1.1 '+status+b'\r\nContent-Length: %d\r\n\r\n'%len(body)+body

token = b'header.'+b'a'*980+b'.signature'
def login_post(data):
    headers, body = data.split(b'\r\n\r\n', 1)
    assert headers.startswith(b'POST /v1/accounts:signInWithPassword?key=api-key HTTP/1.1')
    assert json.loads(body) == {'email':'device@example.com','password':'local-fixture','returnSecureToken':True}
    reply=json.dumps({'idToken': token.decode(), 'expiresIn': '3600'}).encode()
    return (b'HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n'
            + b''.join(b'%x\r\n'%len(part)+part+b'\r\n' for part in (reply[:70],reply[70:]))
            + b'0\r\n\r\n')

def command_get(data):
    assert data.startswith(b'GET /devices/SANDWITCH001/command.json?auth='+token+b' HTTP/1.1')
    deadline=lib.firebase_expiry()
    wire = f'E{deadline};B;42,1,28,1;42,2,21,75;42,3,30,432,32,18;42,4,29,127,86400,1,2,3,3600,4,5,21600'
    return http_reply(b'200 OK',json.dumps(wire).encode())

def state_put(data, connection=b"keep-alive"):
    headers, body=data.split(b'\r\n\r\n',1)
    assert headers.startswith(b'PUT /devices/SANDWITCH001/state.json?print=silent&auth='+token+b' HTTP/1.1')
    assert b'Connection: '+connection in headers
    state=json.loads(body)
    assert state['ack']==42 and state['result']==1
    assert state['ts']=={'.sv':'timestamp'}
    assert list(state['ports'])==['P%d'%port for port in range(1,34)]
    assert all(len(value)==192 for value in state['ports'].values())
    assert state['ports']['P1'].startswith('1,3,0,526f6f6d,,215,0.')
    assert state['ports']['P29'].rstrip('~').endswith(',21600.')
    return http_reply(b'204 No Content')

lib.start_firebase()
firebase_exchange('identitytoolkit.googleapis.com',login_post)
lib.firebase_dns()
firebase_exchange('test.firebaseio.com',command_get,state_put,command_get,state_put,
                  next_cycles=(2,),close_idle=True)
lib.check_firebase(2)
lib.restart_firebase_cycle(4)

def command_close(data):
    return command_get(data).replace(b'Content-Length:', b'Connection: close\r\nContent-Length:', 1)

firebase_exchange('test.firebaseio.com',command_close)
lib.firebase_dns()
firebase_exchange('test.firebaseio.com',lambda data: state_put(data, b'close'))
lib.check_firebase(3)
assert not busy.value
print('Firebase: two cycles on one TLS connection, idle FIN recovery and normal closing OK')

trace=(c.c_char*32768).in_dll(lib,'sessionTrace').value
for event in (b'[SMTPS] TLS handshake', b'[SMTPS] TLS OK', b'[SMTPS] Blad autoryzacji 535',
              b'[SMTPS] Przyjeto 250', b'[SMTPS] Timeout ARP', b'[Firebase] DNS OK',
              b'[Firebase] TLS OK', b'[Firebase] POST logowanie', b'[Firebase] GET polecenie',
              b'[Firebase] PUT stan', b'[Firebase] HTTP 204', b'[Firebase] Keep-alive'):
    assert event in trace, event
for private in (b'secret',b'c2VjcmV0',b'login@test',b'api-key',b'local-fixture',b'auth=',b'device@example.com'):
    assert private not in trace
print('SMTPS and Firebase console events and privacy OK')
