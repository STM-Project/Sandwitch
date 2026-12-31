"""Exercise the actual Ethernet HTTP admission and TCP reply code on host."""
from pathlib import Path
import tempfile
import subprocess

root = Path(__file__).resolve().parents[1]
src = (root/'Src/eth.c').read_text('latin1')
header = (root/'Inc/eth.h').read_text('latin1')

def part(text, start, end):
    a = text.index(start)
    return text[a:text.index(end, a)]

code = r'''
#include <stdint.h>
#include <string.h>
#include <assert.h>
#include "session_capture.h"
#include <arpa/inet.h>
#define HTONL htonl
#define HTONS htons
#define IP_PROTO_TCP 6
#define HTTP_task_LEN 8
#define HTTP_CACHE_TIME_TO_LIVE 6
#define _Net_stack_start 0
#define MAX_FRAMELEN 1530
#define HTTP_JS_PATH "/ui-20.js"
#define PLOT_JS_PATH "/charts-20.js"
static unsigned char Operation_DATA_SRAM[MAX_FRAMELEN];
static struct {unsigned vit,port,seq,ack;} HTTP[8];
static int http_wstrz,port_ux,sent,lanPoll;
#define netChecksum_udp_tcp(a,b,c) 0
#define ipSend(a,b,c,n,d,e) do { assert(n==20); ++sent; } while(0)
''' + part(header,'// The TCP header','// Ethernet/ARP') + '''
typedef struct {struct {uint32_t srcipaddr,destipaddr;} ip;
                struct netTcpHeader tcp;} tcpip_hdr;
''' + part(src,'void tcpSend(', 'void udpSend(') + part(src,'static unsigned char waitingFrame','static void finishHttpResponse') + r'''
int main(void){
    tcpip_hdr p={.ip={11,12},.tcp={.srcport=99,.destport=80,.ackno=123,.flags=16}};
    unsigned char save[]="GET /lpc.cgi?x=1 HTTP/1.1";
    assert(!deferHttpData(&p,54,save,0) && !sent);
    tcpip_hdr stale=p;
    assert(deferHttpData(&stale,90,save,sizeof save));
    assert(sent==1 && stale.tcp.flags==4 && stale.tcp.seqno==123);
    assert(stale.tcp.srcport==80 && stale.tcp.destport==99);
    HTTP[2].vit=1; HTTP[2].port=99; HTTP[2].ack=123; httpPeer[2]=11;
    http_wstrz=1; port_ux=1;
    Operation_DATA_SRAM[60]=5;
    assert(deferHttpData(&p,90,save,sizeof save));
    assert(waitingLength==90 && waitingSlot==2 && HTTP[2].vit==6);
    Operation_DATA_SRAM[60]=6;
    assert(deferHttpData(&p,90,save,sizeof save) && waitingFrame[60]==5);
    cancelWaiting(2);
    assert(!waitingLength && !waitingFrame[60]);
    p.tcp.flags=24;
    assert(deferHttpData(&p,90,(unsigned char*)"GET /lan ",9) && waitingLength);
    cancelWaiting(2);
    HTTP[2].seq++;
    assert(deferHttpData(&p,90,save,sizeof save) && !waitingLength);
    http_wstrz=0;
    assert(!deferHttpData(&p,90,save,sizeof save));
}
'''
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp)/'http'
    subprocess.run(['gcc','-I',root/'Inc','-I',root/'tests','-x','c','-','-o',exe],input=code,text=True,check=True)
    subprocess.run([exe],check=True)
