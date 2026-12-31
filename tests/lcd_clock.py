"""Check clock row reservations and surplus allocation on the host."""
from pathlib import Path
import tempfile, subprocess

src = (Path(__file__).resolve().parents[1]/'Src/lcd.c').read_text('latin1')
code = r'''
#include <assert.h>
#include <stdint.h>
#define _Size_wy 6
#define _Size_we 6
#define _Size__s_gpio 18
static int t_wy[]={13,14,15,16,17,18},t_we[]={7,8,9,10,11,12};
static struct {struct {int val;} s_GPIO[18];} Const;
#define WyszukajNrCzujkiDlaPortu(p) ((p)-1)
#define WyszukajNrCzujkiDlaPortu_2(p) ((p)+5)
''' + src[src.index('enum { CLOCK_SENSOR'):src.index('static void drawClock')] + r'''
int main(void){
    for(int a=0;a<=6;a++) for(int b=0;b<=6;b++) for(int c=0;c<=6;c++){
        int counts[]={a,b,c}, modes[]={2,4,0}, freeRows=0, spare=0;
        for(int r=0;r<3;r++){
            for(int i=0;i<6;i++) Const.s_GPIO[r*6+i].val=i<counts[r]?modes[r]:5;
            if(!counts[r]) freeRows++;
            if(counts[r]>2) spare+=counts[r]-2;
        }
        ClockLayout l={0};
        clockLayout(&l);
        int seen[3][6]={0},extras=0;
        for(int r=0;r<3;r++){
            assert(l.count[r]<=2);
            if(counts[r]) assert(l.count[r]==(counts[r]>1?2:1));
            else extras+=l.count[r];
            for(int i=0;i<l.count[r];i++){
                ClockTile t=l.row[r][i];
                assert(t.kind<3 && t.index<counts[t.kind]);
                assert(!seen[t.kind][t.index]++);
                if(counts[r]) assert(t.kind==r && t.index==i);
            }
        }
        assert(extras==(spare<2*freeRows?spare:2*freeRows));
    }
    for(int i=0;i<18;i++) Const.s_GPIO[i].val=i<12?5:i<15?0:1;
    ClockLayout pwm={0};
    clockLayout(&pwm);
    assert(pwm.row[2][0].index==3 && pwm.row[2][1].index==4);
    assert(pwm.row[0][0].index==5 && pwm.row[0][0].mode==1);
    for(int i=0;i<18;i++) Const.s_GPIO[i].val=i<3?9:5;
    ClockLayout l={0};
    clockLayout(&l);
    for(int r=0;r<3;r++){
        assert(l.count[r]==2 && l.row[r][0].index==r);
        assert(l.row[r][1].rh && l.row[r][1].index==r+6);
    }
}
'''
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp)/'clock'
    subprocess.run(['gcc','-x','c','-','-o',exe],input=code,text=True,check=True)
    subprocess.run([exe],check=True)
