// One existing 2 KiB page per output state. Legacy pages start with a
// pulse count. Commit the new format marker only after verifying the data.
#define IR_MARKER 0xAC51u
#define IR_LIMIT (FLASH_PAGE_SIZE/2u-4u)
_Static_assert(FLASH_PAGE_SIZE==2048 && _Size_ir==7, "IR page layout");

static const uint16_t *ir_page(unsigned slot)
{
    return (const uint16_t *)(_AdrFlashToIR + slot*FLASH_PAGE_SIZE);
}

static uint16_t ir_crc(const uint16_t *data,unsigned n,unsigned hz)
{
    uint16_t crc=0xffff;
    for(unsigned i=0;i<n+2;i++){
        crc^=i==0?n:i==1?hz:data[i-2];
        for(unsigned b=0;b<16;b++)
            crc=(crc>>1)^((crc&1)?0xa001:0);
    }
    return crc;
}

static int ir_store(unsigned slot,const uint16_t *data,unsigned n,unsigned hz)
{
    if(slot>=2*_Size_ir || n>IR_LIMIT || !(n&1) || n<3 || hz<36000 || hz>40000) return 0;
    const uint16_t *p=ir_page(slot);
    uint16_t header[]={IR_MARKER,n,hz,ir_crc(data,n,hz)};
    if(!memcmp(p,header,sizeof header) && !memcmp(p+4,data,2*n)) return 1;
    FLASH_EraseInitTypeDef erase={.TypeErase=FLASH_TYPEERASE_PAGES,
        .PageAddress=(uintptr_t)p,.NbPages=1};
    uint32_t error;
    if(HAL_FLASH_Unlock()!=HAL_OK) return 0;
    int ok=HAL_FLASHEx_Erase(&erase,&error)==HAL_OK;
    for(unsigned i=n+4;ok && i;){
        --i;
        uint16_t v=i<4?header[i]:data[i-4];
        ok=HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD,(uintptr_t)(p+i),v)==HAL_OK &&
            *(volatile const uint16_t *)(p+i)==v;
    }
    return HAL_FLASH_Lock()==HAL_OK && ok;
}

// Return zero only for the old format so the original reader can handle it.
int ir_replay(unsigned slot)
{
    if(slot>=2*_Size_ir) return 1;
    const uint16_t *p=ir_page(slot);
    if(p[0]!=IR_MARKER) return 0;
    unsigned n=p[1],hz=p[2];
    if(n>=3 && n<=IR_LIMIT && (n&1) && hz>=36000 && hz<=40000 &&
       ir_crc(p+4,n,hz)==p[3] && (ports()&(1u<<(slot/2))))
        emit(slot/2,p+4,n,hz,0);
    return 1;
}
