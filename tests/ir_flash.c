// gcc -std=c11 tests/ir_flash.c -o /tmp/ir_flash && /tmp/ir_flash
#include <assert.h>
#include <stdint.h>
#include <string.h>
#define _Size_ir 7
#define FLASH_PAGE_SIZE 2048
#define HAL_OK 0
#define FLASH_TYPEPROGRAM_HALFWORD 1
#define FLASH_TYPEERASE_PAGES 2
static uint16_t flash[14][1024];
#define _AdrFlashToIR ((uintptr_t)flash)
typedef struct {unsigned TypeErase; uintptr_t PageAddress; unsigned NbPages;} FLASH_EraseInitTypeDef;
static unsigned unlocked, erased, fail, sends, channel, length, carrier;
static int HAL_FLASH_Unlock(void){ unlocked=1;return 0; }
static int HAL_FLASH_Lock(void){ unlocked=0;return 0; }
static int HAL_FLASHEx_Erase(FLASH_EraseInitTypeDef *e,uint32_t *err){
    assert(unlocked && e->NbPages==1);
    memset((void*)e->PageAddress,255,2048);
    erased++;
    return 0;
}
static int HAL_FLASH_Program(int type,uintptr_t addr,uint16_t v){
    assert(unlocked && type==1);
    if(fail)return 1;
    *(uint16_t*)addr=v;
    return 0;
}
static unsigned ports(void){return 127;}
static int emit(unsigned ch,const uint16_t *d,unsigned n,unsigned hz,int feedback){
    assert(!feedback && d[0]==4480);
    channel=ch;length=n;carrier=hz;sends++;
    return 1;
}
#include "../IR/ir_flash.inc"
int main(void){
    uint16_t raw[1023]={4480,4480};
    for(unsigned i=2;i<1023;i++)raw[i]=560;
    for(unsigned i=0;i<14;i++){
        assert(!ir_replay(i));
        assert(ir_store(i,raw,67+i*2,38000));
        assert(!unlocked && !sends);
        assert(ir_store(i,raw,67+i*2,38000) && erased==i+1);
    }
    assert(!ir_store(14,raw,67,38000));
    assert(!ir_store(13,raw,1021,38000));
    for(unsigned i=0;i<14;i++){
        assert(ir_replay(i) && sends==i+1 && length==67+i*2 && channel==i/2);
    }
    assert(ir_store(13,raw,1019,36700));
    assert(ir_replay(13) && length==1019 && carrier==36700);
    flash[13][100]^=1;
    assert(!ir_replay(13) && sends==15 && ir_saved(6)==1);
    fail=1;
    assert(!ir_store(13,raw,853,38000) && !unlocked);
    assert(flash[13][0]==65535 && !ir_replay(13));
    for(unsigned i=0;i<14;i++){
        flash[i][0]=67+2*i;
        memcpy(flash[i]+1,raw,2*flash[i][0]);
        assert(ir_replay(i) && length==67+2*i && channel==i/2 && carrier==38000);
    }
    flash[0][1]=0xffff;
    assert(!ir_replay(0));
}
