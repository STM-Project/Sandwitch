/*
 * irda.c
 *
 *  Created on: 23.08.2018
 *      Author: Elektronika RM
 */

#include "stm32f1xx_hal.h"

#include "irda.h"
#include "modem_uart.h"
#include "port_profile.h"
#include "gpio.h"
#include "zdarzenia.h"

// The legacy TIM6 path alone needs this buffer. Keep it out of COMMON
// so --gc-sections can drop it when only the scope driver is linked.
unsigned short buf_irda[_Dlug_buf_ir+100] = {0};


void MX_TIM6_Init_IRDA(void)
{

	  htim6.Instance = TIM6;
	  htim6.Init.Prescaler = 63;
	  htim6.Init.CounterMode = TIM_COUNTERMODE_UP;
	  htim6.Init.Period = 60000;
	  htim6.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
	  if (HAL_TIM_Base_Init(&htim6) != HAL_OK)
	  {
	    Error_Handler();
	  }

	  if (HAL_TIM_Base_Start(&htim6) != HAL_OK)
	  {
	  	        Error_Handler();
	  }

}

void TsopGpioKonfig()
{
	SetPinAsInput(TSOP_GPIO, TSOP_GPIO_nr);
}

void czysc_bufory(void)
{
     int i;

	 for(i=0;i<_Dlug_buf_ir;i++)
	 {
	      buf_irda[i]=0;
	 }
}


int do_buf_kod_pilota(void)  //irda
{
    unsigned short j,i,m;    unsigned long	ttime_out=0;  char kil;

    MX_TIM6_Init_IRDA();


    start:
	czysc_bufory();

	__HAL_TIM_SET_COUNTER(&htim6,0);
	kil=0;
	while(TM_GPIO_GetInputPinValue(TSOP_GPIO,TSOP_GPIO_nr)==0)   // czekanie na opadajace zbocze
    {
		if(__HAL_TIM_GET_COUNTER(&htim6)>50000)
		{
		    if(kil>0){  init_timer_delay();   return 0;   }
		    else
		    {
		    	kil++;
		    	__HAL_TIM_SET_COUNTER(&htim6,0);
		    }
        }
    }
	while(TM_GPIO_GetInputPinValue(TSOP_GPIO,TSOP_GPIO_nr)==1)
    {
		if(__HAL_TIM_GET_COUNTER(&htim6)>50000)
		{
			if(kil>0){  init_timer_delay();  return 0;   }
			else
			{
				kil++;
				__HAL_TIM_SET_COUNTER(&htim6,0);
			}
		}

    }



	__HAL_TIM_SET_COUNTER(&htim6,0);
	j=1;

	for(i=0;i<(_Dlug_buf_ir/2);i++)
	{
       //while((PINA&0x08)==0x00)
	    kil=0;
	    while(TM_GPIO_GetInputPinValue(TSOP_GPIO,TSOP_GPIO_nr)==0)
	   {
           if(__HAL_TIM_GET_COUNTER(&htim6)>50000)
		   {
			   //czysc_bufory();

			   //lcdxy(0,23); piszdlcd('Y');
			   if(kil==0)
			   {
				   __HAL_TIM_SET_COUNTER(&htim6,0);
			      kil=1;
			   }
			   else goto start1;





		   }
	   }


	   if(kil==1) buf_irda[j++]=50000;
	   else       buf_irda[j++]=__HAL_TIM_GET_COUNTER(&htim6);
	   __HAL_TIM_SET_COUNTER(&htim6,0);



	    kil=0;
	    while(TM_GPIO_GetInputPinValue(TSOP_GPIO,TSOP_GPIO_nr)==1)
	   {
           if(__HAL_TIM_GET_COUNTER(&htim6)>50000)
		   {
               //czysc_bufory();
               //lcdxy(1,23); piszdlcd('Y');
               if(kil==0)
			   {
            	   __HAL_TIM_SET_COUNTER(&htim6,0);
			      kil=1;
			   }
			   else goto start1;
		   }
	   }


	   if(kil==1) buf_irda[j++]=50000;
	   else       buf_irda[j++]=__HAL_TIM_GET_COUNTER(&htim6);
	   __HAL_TIM_SET_COUNTER(&htim6,0);

    }

	start1:  dbg3("t");

    if(j<19) goto start;




       m=0;
	   while(buf_irda[1+m]!=0x0000)
	   {
            m++;
	   }
       buf_irda[0]=m;

       init_timer_delay();
       return 1;

}


void wyslij_z_buf_na_podczer(int port)
{
  unsigned short j,i,m,h;   unsigned char p;

   GPIO_TypeDef* GPIOx;
   uint16_t GPIO_Pin;

   NrPortuNaPortZewn(port, &GPIOx, &GPIO_Pin);


  __HAL_TIM_SET_COUNTER(&htim6,0);


	j=1;  m=1;

	   for(i=0;i<buf_irda[0];i++)
	   {
		  __HAL_TIM_SET_COUNTER(&htim6,0);
		  // asm("wdr");
          while(__HAL_TIM_GET_COUNTER(&htim6)<buf_irda[m])
          {   for(h=0;h<(14*8);h++) asm("nop");
              TM_GPIO_SetPinHigh(GPIOx, GPIO_Pin);
    	      for(h=0;h<(14*8);h++) asm("nop");
    	      TM_GPIO_SetPinLow(GPIOx, GPIO_Pin);  //dbg(".");
          }
          m++; i++;
          __HAL_TIM_SET_COUNTER(&htim6,0);
		  //asm("wdr");
          while(__HAL_TIM_GET_COUNTER(&htim6)<buf_irda[m])
          {
	   	      asm("nop");
          }
	      m++;
       }



   asm("nop");

}



extern void ZapisZdarzenia(char,int,int);
extern int GPIO_PK(int p);
extern void PobierzCzas(uint8_t *buf);

static int member(unsigned p)
{
    unsigned port=t_wy[p];
    if(!panelVisible(port) || !port || port>_Size__s_gpio || !Const.s_Rot[0].ma[p]) return 0;
    unsigned mode=Const.s_GPIO[port-1].val;
    return mode==0 || mode==8;
}

static unsigned stages(void)
{
    unsigned bits=0;
    for(unsigned p=0;p<_Size_wy;p++)
        if(member(p)) bits|=Const.s_Rot[0].ma[p];
    return bits;
}

int RotacjaOnCzyOFF(void){ return stages()!=0; }

static int drive(unsigned p,int on)
{
    unsigned bit=1u<<(p%16);
    unsigned old=Const.s_WY[p/16].val & bit;
    if(on) Const.s_WY[p/16].val|=bit;
    else Const.s_WY[p/16].val&=~bit;
    if(GPIO_PK(p)) return 1;
    Const.s_WY[p/16].val=(Const.s_WY[p/16].val&~bit)|old;
    return 0;
}

enum { NORMAL, HOT, COLD, WAITING=8 };
static unsigned pending;
static uint32_t since, nextMinute;
static int restore;

static void apply(void)
{
    int failed=0;
    // Start the replacement before stopping the previous unit.
    for(int on=1;on>=0;--on)
        for(unsigned p=0;p<_Size_wy;p++) if(member(p)){
            int wanted=wstrz==HOT || (wstrz==NORMAL && (Const.s_Rot[0].ma[p]&(1u<<NrRot)));
            if(wanted!=on || (!on && failed)) continue;
            if(!drive(p,on) && on) failed=1;
        }
    if(wstrz==HOT) ZapisZdarzenia(_ZdaRot,_AllPkOn,0);
    else if(wstrz==COLD) ZapisZdarzenia(_ZdaRot,_AllPkOf,0);
    else ZapisZdarzenia(_ZdaRot,_RotKon,0);
}

static void alarmRelay(int on)
{
    for(unsigned p=0;p<_Size_wy;p++)
        if(t_wy[p]==__Port_PK_6 && Const.s_GPIO[__Port_PK_6-1].val==11 && !Const.s_Term[p].nr_temp)
            drive(p,on);
}

static int temperatureChange(void)
{
    const struct s_Rotacja *r=Const.s_Rot;
    unsigned port=panelPort(0), target=wstrz;
    if(!port || port>_Size__s_gpio || r->max<=r->min ||
       (Const.s_GPIO[port-1].val!=2 && Const.s_GPIO[port-1].val!=9)){
        target=NORMAL;
    } else {
        unsigned i=0;
        while(i<_Size__s_Czujki_info && Const.s_Czujki[i].addr_DS[8]!=port) ++i;
        if(i==_Size__s_Czujki_info || Var.value[i]==0x7fff){
            pending=wstrz;
            return 0;
        }
        int temp=Var.value[i], h=r->hist>0?r->hist/2:0;
        if(temp>r->max+h) target=HOT;
        else if(temp<r->min-h) target=COLD;
        else if(temp<r->max-h && temp>r->min+h) target=NORMAL;
    }
    uint32_t now=HAL_GetTick();
    if(target!=pending){ pending=target; since=now; }
    if(target==wstrz || (uint32_t)(now-since)<1000u*r->reak) return 0;
    if(wstrz==HOT || target==HOT) alarmRelay(target==HOT);
    wstrz=target;
    return 1;
}

// Minutes since 2000-01-01. An unset RTC must not advance the schedule.
static uint32_t rtcMinute(void)
{
    static const unsigned short offset[]={0,31,59,90,120,151,181,212,243,273,304,334};
    uint8_t t[7];
    PobierzCzas(t);
    unsigned y=t[0],m=t[1],d=t[2];
    if(!m || m>12 || !d || d>31 || t[4]>23 || t[5]>59 || y>99) return 0;
    unsigned days=y*365+(y+3)/4+offset[m-1]+(m>2 && y%4==0)+d-1;
    return days*1440u+60u*t[4]+t[5];
}

static void remember(void)
{
    RotCzasNext=nextMinute%1440;
    HAL_RTCEx_BKUPWrite(&hrtc,RTC_BKP_DR5,RotCzasNext);
    HAL_RTCEx_BKUPWrite(&hrtc,RTC_BKP_DR7,nextMinute/1440);
    // Mark absolute dates separately from the legacy day counter.
    HAL_RTCEx_BKUPWrite(&hrtc,RTC_BKP_DR6,0x5200u|(wstrz<<4)|NrRot);
}

void rotationReset(void)
{
    if(wstrz==HOT) alarmRelay(0);
    wstrz=pending=restore=0;
    NrRot=WAITING;
    nextMinute=0;
    remember();
}

void Redudancja0_po_RST(void)
{
    unsigned saved=HAL_RTCEx_BKUPRead(&hrtc,RTC_BKP_DR6);
    unsigned minute=HAL_RTCEx_BKUPRead(&hrtc,RTC_BKP_DR5);
    unsigned day=HAL_RTCEx_BKUPRead(&hrtc,RTC_BKP_DR7);
    wstrz=pending=0;
    if(saved>=0x5200 && saved<=0x5228 && (saved&15)<=WAITING && minute<1440 && day<36600){
        NrRot=saved&15;
        wstrz=pending=(saved>>4)&3;
        nextMinute=day*1440u+minute;
    } else {
        NrRot=saved<8?saved:WAITING;
        nextMinute=0;
    }
    restore=1;
}

void Rotacja(void)
{
    unsigned bits=stages();
    if(!bits) return;
    const struct s_Rotacja *r=Const.s_Rot;
    uint32_t now=rtcMinute(), period=r->dob?1440u*r->dob:r->intrv;
    int changed=temperatureChange();
    if(changed) remember();
    if(restore && wstrz==HOT) alarmRelay(1);
    if(NrRot>=8 || !(bits&(1u<<NrRot))) NrRot=WAITING;
    if(now && period && r->sta<1440){
        if(!nextMinute || nextMinute>now+(period>1440?period:1440)){
            nextMinute=now-now%1440+r->sta;
            if(nextMinute<now) nextMinute+=1440;
            remember();
        }
        if(now>=nextMinute){
            unsigned count=0;
            for(unsigned b=bits;b;b>>=1) count+=b&1;
            unsigned elapsed=(now-nextMinute)/period+1;
            nextMinute+=elapsed*period;
            // Skip missed periods without pulsing outputs for past stages.
            unsigned steps=1+(elapsed-1)%count;
            while(steps--){
                unsigned n=NrRot==WAITING?0:(NrRot+1)%8;
                while(!(bits&(1u<<n))) n=(n+1)%8;
                NrRot=n;
            }
            remember();
            if(wstrz==NORMAL) changed=1;
        }
    }
    if(changed || (restore && (wstrz!=NORMAL || NrRot<WAITING))) apply();
    restore=0;
}
