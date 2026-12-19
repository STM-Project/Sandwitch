"""Simulate TSOP edges through firmware interrupt, storage and replay."""
from pathlib import Path
import subprocess
import tempfile

tests=Path(__file__).resolve().parent
src=(tests.parent/'IR/ir_scope.c').read_text()
code=(tests/'ir_flash.c').read_text().split('int main(void)')[0]+r'''
#include <stdio.h>
static struct {unsigned CYCCNT,IDR,PR,IMR;} dev;
#define DWT (&dev)
#define EXTI (&dev)
#define TSOP_GPIO (&dev)
#define TSOP_GPIO_nr 1
#define OK ""
#define __get_PRIMASK() 0
#define __disable_irq()
#define __set_PRIMASK(x)
static unsigned ms,ticks=1,lease,edge,active,edges_per_tick,seq,token;
static uint16_t rx[1024];
static unsigned t_ir[]={21,22,23,24,25,26,27};
static char reply[64];
static unsigned HAL_GetTick(void){return ms;}
static void listen(void){lease=5000;}
''' +src[src.index('static volatile unsigned measuring'):src.index('    if(active && dt>=GAP)')]+'}\n'+src[src.index('void ir_learn_service'):src.index('static char *read_frame')]+r'''
void capture(char *key,unsigned n){
 assert(learn_request(key)==reply);
 for(unsigned i=0;i<=n;i++){
  dev.IDR=i%2;dev.CYCCNT+=i==1?4480:(i==64?35000:560);
  edges_per_tick=0;EXTI2_IRQHandler();
 }
 dev.CYCCNT+=66000;ir_learn_service();
 assert(!learning);
}
int main(void){
 for(unsigned s=0;s<14;s++){
  char key[]="21n ";key[1]+=s/2;if(s%2)key[2]='f';
  capture(key,1019);
  assert(learnResult && ir_replay(s) && channel==s/2 && length==1019 && carrier==38000);
  assert(flash[s][4+63]==35000);
  unsigned before=erased;
  capture(key,1021);assert(!learnResult && before==erased);
  capture(key,12);assert(!learnResult && before==erased);
  learn_request(key);ms+=10001;ir_learn_service();
  assert(!learning && !learnResult && before==erased && ir_replay(s));
 }
 puts("TSOP learning, long gap, all 14 slots, overflow and timeout OK");
}
'''
with tempfile.TemporaryDirectory() as d:
    exe=Path(d)/'learn'
    subprocess.run(['gcc','-std=c11','-I',tests,'-x','c','-','-o',exe],input=code,text=True,check=True)
    subprocess.run([exe],check=True)
