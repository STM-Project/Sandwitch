#pragma once
#include <stdint.h>
enum { FAV_CELLS=14, FAV_PAGES=5, FAV_BASE=3, FAV_RH=14, FAV_EDIT=-100 };
typedef struct { uint16_t cell[FAV_CELLS]; uint8_t layout,manual; } FavPage;
typedef struct { uint32_t tag,revision; FavPage page[5]; uint8_t boot,pad; } Favorites;
static inline int favCount(int layout){return layout==1?8:layout==2?4:layout==3?14:6;}
static inline int favNext(int page,int step){
    return FAV_BASE+((page<FAV_BASE?(step>0?4:0):page-FAV_BASE)+5+step)%5;
}
void favInit(int reset);
void favRead(int page,FavPage *out);
int favSave(unsigned page,FavPage *draft,unsigned boot,uint32_t revision);
int favOption(int id,char *label);
int favNth(int n,char *label);
void favDraw(int first);
int favShow(int page);
char *favHttp(const char *request,int header);
int favSaveLCD(FavPage *pages,unsigned mask,unsigned boot,uint32_t revision);
