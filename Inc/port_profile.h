#pragma once
// Physical IDs in the order of the original SANDWITCH_MICRO TabPort.
#define MICRO_TAG 0x4D493132u
static inline int microMode(void){ return Const.portProfile==MICRO_TAG; }
static inline unsigned panelPort(unsigned i){
    static const unsigned char micro[]={5,6,7,8,9,10,28,21,22,23,24,33};
    if(microMode()) return i<sizeof micro?micro[i]:0;
    return TabPort[i];
}
static inline int panelVisible(unsigned p){
    return !microMode() || (p>=5 && p<=10) || (p>=21 && p<=24) || p==28 || p==33;
}
