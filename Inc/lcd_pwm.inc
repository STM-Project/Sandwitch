#include <string.h>
#include <stdio.h>
// The same channel map and compare scaling as GPIO_PWM in pwm.c.
static int pwmChannel(int i)
{
    for(int p=0;p<_Size_pwm;p++)
        if(t_pwm[p]==t_wy[i]) return p;
    return -1;
}

static int8_t previewChannel=-1;
static uint8_t previewDuty,initialDuty;
static void pwmTile(int first,int i,int x,int y,int w,int h)
{
    int p=pwmChannel(i);
    if(p<0) return;
    unsigned duty=previewChannel==p?previewDuty:Const.s_PWM[p].duty;
    if(duty>100) duty=100;
    if(!first && tabwsklcdwy[i]==duty) return;
    tabwsklcdwy[i]=duty;
    char text[24];
    if(first){
        registerButton(i,x,y,w,h);
        ST7735_FillRectangle(x+1,y+1,w-2,h-2,0x2104);
        ST7735_DrawRectangle(x,y,w,h,0x632c);
        snprintf(text,sizeof text,"PWM%d",p+1);
        ST7735_WriteString(x+7,y+2,text,Font_11x18,ST7735_WHITE,0x2104);
        if(h>=50){
            snprintf(text,sizeof text,"%.20s",Const.s_GPIO[t_wy[i]-1].nazwa);
            ST7735_WriteString(x+(w-7*(int)strlen(text))/2,y+h-14,text,Font_7x10,ST7735_WHITE,0x2104);
        }
    }
    int unit=h==30?Font_Percent9:h==90?Font_16x26:Font_11x18;
    int right=x+w-7-(h==30?9:h==90?16:11);
    int top=y+(h==50?1:2);
    snprintf(text,sizeof text,"%3u",duty);
    ST7735_WriteString(right-4-3*(h==90?24:h==50?16:11),top,text,
                       h==90?Font_24x48:h==50?Font_16x26:Font_11x18,0x663f,0x2104);
    // Last ink rows: digits 14/20/41, percent 11/14/20.
    if(first) ST7735_WriteString(right,top+(h==90?21:h==50?6:3),"%",unit,0x663f,0x2104);
    if(h==90){
        int pos=x+8+((w-17)*duty+50)/100;
        // The entire thumb stays inside the tile at both endpoints.
        if(!first){
            ST7735_FillRectangle(x+2,y+51,w-4,8,0x2104);
            ST7735_FillRectangle(x+2,y+68,w-4,6,0x2104);
        }
        ST7735_FillRectangle(x+2,y+59,pos-x-2,9,0x663f);
        ST7735_FillRectangle(pos,y+59,x+w-2-pos,9,0x632c);
        ST7735_FillRectangle(pos-6,y+51,13,23,ST7735_WHITE);
        return;
    }
    int cy=y+(h==30?24:31),pos=x+8+((w-17)*duty+50)/100;
    int radius=h==30?3:4;
    // Overwrite the previous thumb without clearing the tile.
    if(!first){
        ST7735_FillRectangle(x+5,cy-radius,w-10,radius-1,0x2104);
        ST7735_FillRectangle(x+5,cy+2,w-10,radius-1,0x2104);
    }
    ST7735_FillRectangle(x+5,cy-1,pos-x-5,3,0x663f);
    ST7735_FillRectangle(pos,cy-1,x+w-5-pos,3,0x632c);
    ST7735_FillRectangle(pos-3,cy-radius,7,2*radius+1,ST7735_WHITE);
}

int saveSettingsRange(int cel,int len);
void GPIO_PWM(int p);
void lcdPwmSlide(int i,int x,int phase)
{
    if(phase!=1) previewChannel=-1;
    int p=pwmChannel(i);
    if(p<0 || Const.s_GPIO[t_wy[i]-1].val!=1) return;
    if(phase==0){
        initialDuty=previewDuty=Const.s_PWM[p].duty;
        return;
    }
    // A concurrent HTTP or Modbus update takes precedence.
    if(Const.s_PWM[p].duty!=initialDuty){ previewChannel=-1; return; }
    if(phase==2){
        if(initialDuty==previewDuty) return;
        Const.s_PWM[p].duty=previewDuty;
        if(!saveSettingsRange((int)(uintptr_t)&Const.s_PWM[p],sizeof Const.s_PWM[p]))
            dbg3("[Touch] PWM blad zapisu\r\n");
        return;
    }
    int w=buttons[i].w?buttons[i].w:320;
    int span=w-17,dx=x-buttons[i].x-8;
    int duty=dx<=0?0:dx>=span?100:(dx*100+span/2)/span;
    if(duty==previewDuty) return;
    previewChannel=p;
    previewDuty=duty;
    // Update the preloaded compare register without restarting the timer.
    TIM_TypeDef *tim=p==0?TIM4:p==1?TIM8:TIM3;
    if(!(tim->CR1 & TIM_CR1_CEN)) GPIO_PWM(p);
    {
        unsigned pulse=tim->ARR*duty/100;
        if(p==0) tim->CCR4=pulse;
        else if(p==1) tim->CCR1=pulse;
        else tim->CCR2=pulse;
    }
    pwmTile(0,i,buttons[i].x,buttons[i].y,w,buttons[i].h);
}
