/*
 * http.h
 *
 *  Created on: 10.03.2018
 *      Author: Elektronika RM
 */

#ifndef HTTP_H_
#define HTTP_H_


#include "define.h"
#include <modem_uart.h>




#define HTTP_len_txt    30
#define HTTP_len_temp    5

extern UART_HandleTypeDef huart2;
//extern IWDG_HandleTypeDef hiwdg;

#ifdef _BootLoader
  #define _Len_PagesBufferX    2    //ilosc stron
  #define _Len_PagesBufferY    4    //ilosc fragmentow stron
#endif

#ifndef _BootLoader
  //#define _Len_PagesBufferX    20    //ilosc stron
  #define _Len_PagesBufferY    150   //ilosc fragmentow stron
#endif


char *FragmentPagePointer, *HttpPagesBuffer[_Len_PagesBufferY];
int WhichPage,WhichPage_p, WhichFragmentPage;
int FragmentPagePacketCounter, FragmentPagePacketNumber;
int PacketLen, HttpPort;
int HttpCount;
int licz_htt,scroll;
unsigned short HttpInfoUploadBits;

#define HTTP_Len_Reload    6
char HttpReload[HTTP_Len_Reload*50];

int HttpCountOffset[_Size__s_Czujki_info];
char w;
int size_mapa, itx_mapa, size_mapa2;

//UWAGA !!!!! Znak:     '---'    ZAREZERWOWANY dla BOOT`a


//static const char HttpRefresh[]="HTTP/1.0 200 OK\r\nCache-Control: no-store\r\nContent-Type: text/html\r\nConnection: close\r\n\r\n<html><head><link rel=\"shortcut icon\" href=\"data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAABAAAAAOCAIAAACpTQvdAAAACXBIWXMAAA7DAAAOwwHHb6hkAAAAB3RJTUUH3wcKCyMGqb4FmwAAAfdJREFUKM9Vks1qU2EQhme+n/OXpEmOJ7aatgSLTaVQcRnQRYsIgrcgeBFuBbdeQBEX3oVbFVdmIdpCC4Kb1sbaptFUc3JOTr7vzLiI6c+zmhfeh4FhgC8z6OybNGGiSSQispamkZmRmWHK8Kjz4dlTyuzd5y9mFhf/Hhz0dnfjw8OwuVJvtaTjAICCC3S3Ph5/3jnd+zF/762JB582N9PeCRM1Nu7XVl/7UXRJsKMk7fdQgFMqfnn1Mh+Plx4+KNWvA8FM44YKgkntwgYGRARAJgqXb649eXyluayDQGjHLUeAciow/9n7drTdFkKaZAiIbG1jYz261bRxbJOh8gMTx7pUdssRAChm6n3din9+t3GcZykKwcx+WPOjev/XNiCSNTookjXA4FYigULO3WkhClUoStcFZkQ06VA6Tvq7awannOc2TZgp6/fIGgUAhdn5xvqjTvudUypKx0Up99+/ybNeoTaLiI4QQjsAKF0PiBQAAGLYXAtq17o7bZQKmL1KKLQSUgIA51RaWBJaC+0CgDg7knRcvxoJpZlB+0Hx6pzQWkgFAim3k/YlITnujLodppys8aq1sHlb+wXlBf+1KeeTW40qcrVUX0hO+tXm2kxjxY5GZnDqFKvSC85q57/ETMA86vfzbOyFofI8MpkZxtLz1QXhHyaC/Zr5RiqMAAAAAElFTkSuQmCC\"><meta http-equiv=\"refresh\" content=\"0;url=../\"></head><body bgcolor=\"000000\"></body></html>";
static const char HttpRefresh[]="HTTP/1.0 200 OK\r\nCache-Control: no-store\r\nContent-Type: text/html\r\nConnection: close\r\n\r\n<html><head><link rel=\"shortcut icon\" href=\"data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAABAAAAAQCAIAAACQkWg2AAAABGdBTUEAALGPC/xhBQAAACRJREFUOE9jZGj4z0AaAGogCZGmGuQckowf1UBkcI0GKxEBBQA55GigBl4jdAAAAABJRU5ErkJggg==\"><meta http-equiv=\"refresh\" content=\"0;url=../\"></head><body bgcolor=\"000000\"></body></html>";
static const char HttpAuth[]="HTTP/1.1 401 Authorization Required\r\nWWW-Authenticate: Basic realm=\"Obszar chroniony\"\r\nContent-Type: text/html\r\nConnection: close\r\n\r\n<html><head><link rel=\"shortcut icon\" href=\"data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAABAAAAAQCAIAAACQkWg2AAAABGdBTUEAALGPC/xhBQAAACRJREFUOE9jZGj4z0AaAGogCZGmGuQckowf1UBkcI0GKxEBBQA55GigBl4jdAAAAABJRU5ErkJggg==\"><meta http-equiv=\"refresh\" content=\"0;url=../\"></head><body bgcolor=\"000000\"></body></html>";

   //static const char HttpRefreshUpload[]="<html><head><link rel=\"shortcut icon\" href=\"data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAABAAAAAOCAIAAACpTQvdAAAACXBIWXMAAA7DAAAOwwHHb6hkAAAAB3RJTUUH3wcKCyMGqb4FmwAAAfdJREFUKM9Vks1qU2EQhme+n/OXpEmOJ7aatgSLTaVQcRnQRYsIgrcgeBFuBbdeQBEX3oVbFVdmIdpCC4Kb1sbaptFUc3JOTr7vzLiI6c+zmhfeh4FhgC8z6OybNGGiSSQispamkZmRmWHK8Kjz4dlTyuzd5y9mFhf/Hhz0dnfjw8OwuVJvtaTjAICCC3S3Ph5/3jnd+zF/762JB582N9PeCRM1Nu7XVl/7UXRJsKMk7fdQgFMqfnn1Mh+Plx4+KNWvA8FM44YKgkntwgYGRARAJgqXb649eXyluayDQGjHLUeAciow/9n7drTdFkKaZAiIbG1jYz261bRxbJOh8gMTx7pUdssRAChm6n3din9+t3GcZykKwcx+WPOjev/XNiCSNTookjXA4FYigULO3WkhClUoStcFZkQ06VA6Tvq7awannOc2TZgp6/fIGgUAhdn5xvqjTvudUypKx0Up99+/ybNeoTaLiI4QQjsAKF0PiBQAAGLYXAtq17o7bZQKmL1KKLQSUgIA51RaWBJaC+0CgDg7knRcvxoJpZlB+0Hx6pzQWkgFAim3k/YlITnujLodppys8aq1sHlb+wXlBf+1KeeTW40qcrVUX0hO+tXm2kxjxY5GZnDqFKvSC85q57/ETMA86vfzbOyFofI8MpkZxtLz1QXhHyaC/Zr5RiqMAAAAAElFTkSuQmCC\"><meta http-equiv=\"refresh\" content=\"25;url=../\"><script>var now=25;void setInterval(function() {now--; if(now<0) now=0;document.getElementById(\"demo\").innerHTML=now;},1000);</script></head><body><br><br><center><font size=\"5\" color=\"blue\">Za chwile nastapi przekierowanie na strone</font><br><font size=\"6\" color=\"geen\">Aktualizacji Oprogramowania ...</font><br><br><font size=\"6\" color=\"blue\" id=\"demo\">--</font></center></body></html>";
static const char HttpRefreshUpload[]="<html><head><link rel=\"shortcut icon\" href=\"data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAABAAAAAQCAIAAACQkWg2AAAABGdBTUEAALGPC/xhBQAAACRJREFUOE9jZGj4z0AaAGogCZGmGuQckowf1UBkcI0GKxEBBQA55GigBl4jdAAAAABJRU5ErkJggg==\"><meta http-equiv=\"refresh\" content=\"10;url=../\"><script>var now=10;void setInterval(function() {now--; if(now<0) now=0;document.getElementById(\"demo\").innerHTML=now;},1000);</script></head><body><br><br><center><font size=\"5\" color=\"blue\">Za chwile nastapi przekierowanie na strone</font><br><font size=\"6\" color=\"geen\">Aktualizacji Oprogramowania ...</font><br><br><font size=\"6\" color=\"blue\" id=\"demo\">--</font></center></body></html>";

#ifdef _LoRa
static const char HttpRejAgh[]="HTTP/1.0 200 OK\r\nElektronika RM\r\nContent-Type: text/html\r\nConnection: close\r\n\r\n<!DOCTYPE html PUBLIC \"-//WAPFORUM//DTD XHTML Mobile 1.2//EN\"\"http://www.openmobilealliance.org/tech/DTD/xhtml-mobile12.dtd\"><html><head><link rel=\"shortcut icon\" href=\"data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAABAAAAAQCAIAAACQkWg2AAAABGdBTUEAALGPC/xhBQAAACRJREFUOE9jZGj4z0AaAGogCZGmGuQckowf1UBkcI0GKxEBBQA55GigBl4jdAAAAABJRU5ErkJggg==\"></head><body><a href=\"TempWilg.txt\" class=\"shiny-button\">Rejestr Zdarzen</a><br><br><br><br><br><br><br><br><a href=\"/KRZ\"> Kasuj Rejestr Zdarzen</a></body></html>";
#endif

//#define _Size_WskFragmentPage    4000   -> TO MAXYMALNY ROZMIAR JEDNEGO WSKAZNIKA !!!!
static const char Http_PRZEKROCZONO[]="\r\nPRZEKROCZONO itx !!!";

static const char HttpEnd[]="\
\
</body>\x0D\x0A\  
 <script>\x0D\x0A\
 var tyt=[];   tyt[0]=\"<li><a href='main'>Panel odczytowy</a></li><li><a href='3main'>Konfiguracja portow</a></li><li><a href='lan'>Ustawienia sieci LAN</a></li><li><a href='wifi'>Ustawienia sieci WiFi</a></li><li><a href='gsm'>Ustawienia sieci GSM</a></li><li><a href='czas'>Ustawienia czasu</a></li><li><a href='maskisms'>Numery telefonow</a></li><li><a href='maskimail'>Skrzynki e-mail</a></li><li><a href='logic'>Operacje logiczne</a></li><li><a href='rej'>Rejetrator</a></li><li><a href='Rot'>Rotacja</a></li>\";\x0D\x0A\
 document.getElementById(\"tu_menu\").innerHTML=tyt;\x0D\x0A\
 </script>\x0D\x0A\
</html>\x0D\x0A\
\x0D\x0A\
\x0D\x0A\
";

static const char HttpScriptMenu[]="\
 \
  <script>\x0D\x0A\
  var tyt=[];   tyt[0]=\"<li><a href='main'>Panel odczytowy</a></li><li><a href='3main'>Konfiguracja portow</a></li><li><a href='lan'>Ustawienia sieci LAN</a></li><li><a href='wifi'>Ustawienia sieci WiFi</a></li><li><a href='gsm'>Ustawienia sieci GSM</a></li><li><a href='czas'>Ustawienia czasu</a></li><li><a href='maskisms'>Numery telefonow</a></li><li><a href='maskimail'>Skrzynki e-mail</a></li><li><a href='logic'>Operacje logiczne</a></li><li><a href='rej'>Rejetrator</a></li><li><a href='Rot'>Rotacja</a></li>\";\x0D\x0A\
  document.getElementById(\"tu_menu\").innerHTML=tyt;\x0D\x0A\
  </script>\x0D\x0A\
";

static const char Http_AND_OR[]="<option value=\"0\" >--- </option><option value=\"1\" >OR</option><option value=\"2\">AND</option><option value=\"2\">NOR</option><option value=\"2\">NAND</option><option value=\"2\">XOR</option>";
static const char Http_BUF_NOT[]="<option value=\"0\" >--- </option><option value=\"1\" >BUFFER</option><option value=\"1\" >NOT</option>";

static const char HttpScriptLogic_1[]="\
 <canvas id=\"myCanvas\" width=\"1880\" height=\"1230\" style=\"border:5px solid #909090; background:#505050;\">Your browser does not support the HTML canvas tag.</canvas>\x0D\x0A\
 <div id=\"tu_selI1a\"></div><div id=\"tu_selI2a\"></div><div id=\"tu_selI3a\"></div><div id=\"tu_selI4a\"></div><div id=\"tu_selI5a\"></div><div id=\"tu_selI6a\"></div><div id=\"tu_selI7a\"></div> <div id=\"tu_selI8a\"></div>\x0D\x0A\
 <div id=\"tu_sel0a\"></div><div id=\"tu_sel1a\"></div><div id=\"tu_sel2a\"></div><div id=\"tu_sel3a\"></div><div id=\"tu_sel4a\"></div><div id=\"tu_sel5a\"></div><div id=\"tu_sel6a\"></div><div id=\"tu_sel7a\"></div><div id=\"tu_sel8a\"></div>\x0D\x0A\
 <div id=\"tu_selI1b\"></div><div id=\"tu_selI2b\"></div>  <div id=\"tu_selI3b\"></div><div id=\"tu_selI4b\"></div><div id=\"tu_selI5b\"></div><div id=\"tu_selI6b\"></div>  <div id=\"tu_selI7b\"></div> <div id=\"tu_selI8b\"></div>\x0D\x0A\
 <div id=\"tu_sel0b\"></div><div id=\"tu_sel1b\"></div><div id=\"tu_sel2b\"></div><div id=\"tu_sel3b\"></div><div id=\"tu_sel4b\"></div><div id=\"tu_sel5b\"></div><div id=\"tu_sel6b\"></div><div id=\"tu_sel7b\"></div><div id=\"tu_sel8b\"></div>\x0D\x0A\
 <div id=\"tu_selI1c\"></div><div id=\"tu_selI2c\"></div><div id=\"tu_selI3c\"></div><div id=\"tu_selI4c\"></div><div id=\"tu_selI5c\"></div><div id=\"tu_selI6c\"></div><div id=\"tu_selI7c\"></div><div id=\"tu_selI8c\"></div>\x0D\x0A\
 <div id=\"tu_sel0c\"></div><div id=\"tu_sel1c\"></div><div id=\"tu_sel2c\"></div><div id=\"tu_sel3c\"></div><div id=\"tu_sel4c\"></div><div id=\"tu_sel5c\"></div><div id=\"tu_sel6c\"></div><div id=\"tu_sel7c\"></div><div id=\"tu_sel8c\"></div>\x0D\x0A\
 <div id=\"tu_selI1d\"></div><div id=\"tu_selI2d\"></div><div id=\"tu_selI3d\"></div><div id=\"tu_selI4d\"></div><div id=\"tu_selI5d\"></div><div id=\"tu_selI6d\"></div><div id=\"tu_selI7d\"></div><div id=\"tu_selI8d\"></div>\x0D\x0A\
 <div id=\"tu_sel0d\"></div><div id=\"tu_sel1d\"></div><div id=\"tu_sel2d\"></div><div id=\"tu_sel3d\"></div><div id=\"tu_sel4d\"></div><div id=\"tu_sel5d\"></div><div id=\"tu_sel6d\"></div><div id=\"tu_sel7d\"></div><div id=\"tu_sel8d\"></div>\x0D\x0A\
 <div id=\"tu_selI1e\"></div><div id=\"tu_selI2e\"></div><div id=\"tu_selI3e\"></div><div id=\"tu_selI4e\"></div><div id=\"tu_sel0e\"></div><div id=\"tu_sel1e\"></div><div id=\"tu_sel2e\"></div><div id=\"tu_sel3e\"></div><div id=\"tu_sel4e\"></div>\x0D\x0A\
 <div id=\"tu_selI1f\"></div><div id=\"tu_selI2f\"></div><div id=\"tu_selI3f\"></div><div id=\"tu_selI4f\"></div><div id=\"tu_sel0f\"></div><div id=\"tu_sel1f\"></div><div id=\"tu_sel2f\"></div> <div id=\"tu_sel3f\"></div> <div id=\"tu_sel4f\"></div>\x0D\x0A\
 <div id=\"tu_selI1g\"></div><div id=\"tu_selI2g\"></div><div id=\"tu_sel0g\"></div><div id=\"tu_sel1g\"></div><div id=\"tu_sel2g\"></div>\x0D\x0A\
 <div id=\"tu_selWy\"></div><div class=\"pss\" style=\"top:770px; left:1690px;\"><button type=\"submit\" name=\"n_109_zapisz\" class=\"css_button\">Zapisz</button></div><br><br><br>\x0D\x0A\
 </form></body>\x0D\x0A\
 <style>\x0D\x0A\
 .pss {\x0D\x0A\  
  position: absolute;\x0D\x0A\
  top: 110px;\x0D\x0A\
  left: 400px;\x0D\x0A\
  transform: translate(-50%%%, -50%%%);\x0D\x0A\
 }\x0D\x0A\
 .kontener {\x0D\x0A\
  position: relative;\x0D\x0A\
  text-align: center;\x0D\x0A\
  color: black;\x0D\x0A\
 }\x0D\x0A\
 #msl5 select {\x0D\x0A\
 width: 300px;\x0D\x0A\
 border: 0;\x0D\x0A\
 background: #707070;\x0D\x0A\
 color: #fff;\x0D\x0A\
 font-size: 17px;\x0D\x0A\
 padding: 8px 15px;\x0D\x0A\
 }\x0D\x0A\
 #msl0 select {\x0D\x0A\
 width: 252px;\x0D\x0A\
 border: 0;\x0D\x0A\
 color: #fff;\x0D\x0A\
 background: #707070;\x0D\x0A\
 font-size: 13px;\x0D\x0A\
 padding: 2px 5px;\x0D\x0A\
 }\x0D\x0A\
 #msl2 select {\x0D\x0A\
 width: 85px;\x0D\x0A\
 border: 0;\x0D\x0A\
 color: #FFF;\x0D\x0A\
 background: #707070;\x0D\x0A\
 font-size: 13px;\x0D\x0A\
 padding: 2px 5px;\x0D\x0A\
 }\x0D\x0A\
 #msl3 select {\x0D\x0A\
 width: 90px;\x0D\x0A\
 border: 0;\x0D\x0A\
 color: #FFF;\x0D\x0A\
 background: #707070;\x0D\x0A\
 font-size: 13px;\x0D\x0A\
 padding: 2px 5px;\x0D\x0A\
 }\x0D\x0A\
 #msl4 select {\x0D\x0A\
 width: 70px;\x0D\x0A\
 border: 0;\x0D\x0A\
 color: #FFF;\x0D\x0A\
 background: #707070;\x0D\x0A\
 font-size: 13px;\x0D\x0A\
 padding: 2px 5px;\x0D\x0A\
 }\x0D\x0A\</style>\x0D\x0A}";

static const char HttpScriptLogic_2[]="\
 var myVar = setInterval(loadXMLDoc, 10);\x0D\x0A\
var stopp=0,i,k;\x0D\x0A\
\x0D\x0A\
 function roundedRect(ctx,x,y,width,height,radius){\x0D\x0A\
  ctx.beginPath();\x0D\x0A\ 
  ctx.lineWidth = 4;\x0D\x0A\
  ctx.strokeStyle = \"#D0D0D0\";\x0D\x0A\
  ctx.moveTo(x,y+radius);\x0D\x0A\
  ctx.lineTo(x,y+height-radius);\x0D\x0A\
  ctx.arcTo(x,y+height,x+radius,y+height,radius);\x0D\x0A\
  ctx.lineTo(x+width-radius,y+height);\x0D\x0A\
  ctx.arcTo(x+width,y+height,x+width,y+height-radius,radius);\x0D\x0A\
  ctx.lineTo(x+width,y+radius);\x0D\x0A\
  ctx.arcTo(x+width,y,x+width-radius,y,radius);\x0D\x0A\
  ctx.lineTo(x+radius,y);\x0D\x0A\
  ctx.arcTo(x,y,x,y+radius,radius);\x0D\x0A\
  ctx.stroke();\x0D\x0A\ 
}\x0D\x0A\
 function pointer(x,y,width,height,len,col){\x0D\x0A\
   ctx.beginPath();\x0D\x0A\
  ctx.moveTo(x, y);\x0D\x0A\
  if(col==0) ctx.fillStyle=\"#D0D0D0\"; else ctx.fillStyle=\"#63b8ee\";\x0D\x0A\
    ctx.lineTo(x, y+height);\x0D\x0A\  
    ctx.lineTo(x+width, y+height/2);\x0D\x0A\
    ctx.fill();\x0D\x0A\
	ctx.fillRect(x-len, y+height/3, len, (height/3));\x0D\x0A\
 }\x0D\x0A\
 function pointer_(x,y,width,height,len,deg,col){\x0D\x0A\
 ctx.beginPath();\x0D\x0A\
 ctx.save();\x0D\x0A\
 ctx.rotate(deg * Math.PI / 180);\x0D\x0A\
 ctx.moveTo(x, y);\x0D\x0A\
 if(col==0) ctx.fillStyle=\"#D0D0D0\"; else ctx.fillStyle=\"#63b8ee\";\x0D\x0A\
 ctx.lineTo(x, y+height);\x0D\x0A\
 ctx.lineTo(x+width, y+height/2);\x0D\x0A\
 ctx.fill();\x0D\x0A\
 ctx.fillRect(x-len, y+height/3, len, (height/3));\x0D\x0A\
 ctx.restore();\x0D\x0A\
 }\x0D\x0A\
 function myTxt(x,y,txt,color,font){\x0D\x0A\
 ctx.font = font;\x0D\x0A\
 ctx.fillStyle = color;\x0D\x0A\
 ctx.fillText(txt,x,y);\x0D\x0A\
 }\x0D\x0A\
 function Operator(x,y,a,b,txt,tab,out){\x0D\x0A\
 var j;  myTxt(x,y,\"Operator\",\"#FFFFFF\",\"15px Arial\"); myTxt(x+2,y+20,\"logiczny\",\"#FFFFFF\",\"15px Arial\");\x0D\x0A\
 roundedRect(ctx,x-113,y-29,193,225,20); j=0;\x0D\x0A\
 for(var i=a;i<b;i++) pointer(x-137,y-9+i*24,20,15,10,tab[j++]);\x0D\x0A\
 if((x==463)&&(y==111)){ myTxt(x+129,y+117,txt,\"#FFFFFF\",\"15px Arial\"); pointer_(x+99+30,y-250,20,60,15,30,out); }\x0D\x0A\
 else if((x==463)&&(y==952)){ myTxt(x+129,y+57,txt,\"#FFFFFF\",\"15px Arial\"); pointer_(x-485,y+190,20,60,15,-30,out); }\x0D\x0A\
 else if((x==963)&&(y==390)){ myTxt(x+129,y+118,txt,\"#FFFFFF\",\"15px Arial\"); pointer_(x+203,y-538,20,60,15,30,out); }\x0D\x0A\
 else if((x==963)&&(y==671)){ myTxt(x+129,y+57,txt,\"#FFFFFF\",\"15px Arial\"); pointer_(x-410,y+478,20,60,15,-30,out); }\x0D\x0A\
 else{  myTxt(x+129,y+87,txt,\"#FFFFFF\",\"15px Arial\");  pointer(x+99,y+52,20,60,15,out); }\x0D\x0A\
 }\x0D\x0A\
 \x0D\x0A\
 var c = document.getElementById(\"myCanvas\");\x0D\x0A\
 var ctx = c.getContext(\"2d\");\x0D\x0A\
 \x0D\x0A\
 myTxt(850,50,\"Wybor sygnalu wyjsciowego\",\"#9edf0f\",\"bold 20px Arial\");\x0D\x0A\
 \x0D\x0A\
 myTxt(90,70,\"Sygnaly wejsciowe\",\"#9edf0f\",\"bold 18px Arial\");\x0D\x0A\
 Operator(463,111,0,8,'Sygnal A',BinA,OutA);\x0D\x0A\
 Operator(463,391,0,8,'Sygnal B',BinB,OutB);\x0D\x0A\
 Operator(463,671,0,8,'Sygnal C',BinC,OutC);\x0D\x0A\
 Operator(463,952,0,8,'Sygnal D',BinD,OutD);\x0D\x0A\
 \x0D\x0A\
 myTxt(710,405,\"Sygnaly wtórne\",\"#9edf0f\",\"bold 18px Arial\");\x0D\x0A\
 Operator(963,390,2,6,'Sygnal 1',BinE,OutE);\x0D\x0A\
 Operator(963,671,2,6,'Sygnal 2',BinF,OutF);\x0D\x0A\
 \x0D\x0A\
 myTxt(1210,565,\"Sygnaly wtórne\",\"#9edf0f\",\"bold 18px Arial\");\x0D\x0A\
 Operator(1463,531,3,5,ZdAkt,BinG,OutG);\x0D\x0A\
 myTxt(1593,575,\"Sygnal wyjsciowy\",\"#9edf0f\",\"bold 18px Arial\");\x0D\x0A\
";

static const char HttpScriptLogic_3[]="\
\x0D\x0A\
 function loadXMLDoc()\x0D\x0A\
 { \x0D\x0A\
   if(stopp==0)\x0D\x0A\
   { \x0D\x0A\
      stopp=1;\x0D\x0A\
	  txtB=\"<select name=\\\"n_s_SPX \\\" ><option value='0'          >--- </option><option value='1'          >Sygnal A</option><option value='2'          >Sygnal B</option><option value='3'          >Sygnal C</option><option value='4'          >Sygnal D</option></select>\";\x0D\x0A\
      txtC=\"<select name=\\\"n_s_SPX \\\" ><option value='0'          >--- </option><option value='1'          >Sygnal 1</option><option value='2'          >Sygnal 2</option></select>\";\x0D\x0A\
      txtD=\"<select name=\\\"n_s_OLX \\\" ><option value='0'          >--- </option><option value='1'          >BUFFER</option><option value='2'          >NOT</option></select>\";\x0D\x0A\
      txtE=\"<select name=\\\"n_s_OLX \\\" ><option value='0'          >--- </option><option value='1'          >OR</option><option value='2'          >AND</option><option value='3'          >NOR</option><option value='4'          >NAND</option><option value='5'          >XOR</option></select>\";\x0D\x0A\
	  \x0D\x0A\
	  \x0D\x0A\
	  \x0D\x0A\
	txt=txtE.replace(\"n_s_OLX \", \"n_s_OL0a\");   txt=txt.replace(\"'\"+tabSelLog1[0]+\"'         \", \"'\"+tabSelLog1[0]+\"' selected\");   document.getElementById(\"tu_sel0a\").innerHTML=\"<div class='pss' style='top:288px; left:510px;'><div id='msl4'>\"+txt+\"</div></div>\";\x0D\x0A\
	txt=txtE.replace(\"n_s_OLX \", \"n_s_OL0b\");   txt=txt.replace(\"'\"+tabSelLog1[1]+\"'         \", \"'\"+tabSelLog1[1]+\"' selected\");   document.getElementById(\"tu_sel0b\").innerHTML=\"<div class='pss' style='top:568px; left:510px;'><div id='msl4'>\"+txt+\"</div></div>\";\x0D\x0A\
	txt=txtE.replace(\"n_s_OLX \", \"n_s_OL0c\");   txt=txt.replace(\"'\"+tabSelLog1[2]+\"'         \", \"'\"+tabSelLog1[2]+\"' selected\");   document.getElementById(\"tu_sel0c\").innerHTML=\"<div class='pss' style='top:848px; left:510px;'><div id='msl4'>\"+txt+\"</div></div>\";\x0D\x0A\
	txt=txtE.replace(\"n_s_OLX \", \"n_s_OL0d\");   txt=txt.replace(\"'\"+tabSelLog1[3]+\"'         \", \"'\"+tabSelLog1[3]+\"' selected\");   document.getElementById(\"tu_sel0d\").innerHTML=\"<div class='pss' style='top:1128px; left:510px;'><div id='msl4'>\"+txt+\"</div></div>\";\x0D\x0A\
			\x0D\x0A\
	txt=txtE.replace(\"n_s_OLX \", \"n_s_OL0e\");   txt=txt.replace(\"'\"+tabSelLog2[0]+\"'         \", \"'\"+tabSelLog2[0]+\"' selected\");   document.getElementById(\"tu_sel0e\").innerHTML=\"<div class='pss' style='top:568px; left:1010px;'><div id='msl4'>\"+txt+\"</div></div>\";\x0D\x0A\
	txt=txtE.replace(\"n_s_OLX \", \"n_s_OL0f\");   txt=txt.replace(\"'\"+tabSelLog2[1]+\"'         \", \"'\"+tabSelLog2[1]+\"' selected\");   document.getElementById(\"tu_sel0f\").innerHTML=\"<div class='pss' style='top:848px; left:1010px;'><div id='msl4'>\"+txt+\"</div></div>\";\x0D\x0A\
			\x0D\x0A\
	txt=txtE.replace(\"n_s_OLX \", \"n_s_OL0g\");   txt=txt.replace(\"'\"+tabSelLog3[0]+\"'         \", \"'\"+tabSelLog3[0]+\"' selected\");   document.getElementById(\"tu_sel0g\").innerHTML=\"<div class='pss' style='top:708px; left:1510px;'><div id='msl4'>\"+txt+\"</div></div>\";\x0D\x0A\
			\x0D\x0A\
	document.getElementById(\"tu_selWy\").innerHTML=\"<div class='pss' style='top:188px; left:1010px;'><div id='msl5'>\"+txtWy+\"</div></div>\";\x0D\x0A\
			\x0D\x0A\
			\x0D\x0A\
 for(i=1;i<9;i++)\x0D\x0A\
 {\x0D\x0A\
	txt=txtA.replace(\"n_s_SWX \", \"n_s_SW\"+i+\"a\");   txt=txt.replace(\"'\"+tabSelA[i-1]+\"'         \", \"'\"+tabSelA[i-1]+\"' selected\");    k=204+(i-1)*24; document.getElementById(\"tu_sel\"+i+\"a\").innerHTML=\"<div class='pss' style='top:\"+k+\"px; left:190px;'><div id='msl0'>\"+txt+\"</div></div>\";\x0D\x0A\
	txt=txtD.replace(\"n_s_OLX \", \"n_s_OL\"+i+\"a\");   txt=txt.replace(\"'\"+tabSelIA[i-1]+\"'         \", \"'\"+tabSelIA[i-1]+\"' selected\");  k=204+(i-1)*24; document.getElementById(\"tu_selI\"+i+\"a\").innerHTML=\"<div class='pss' style='top:\"+k+\"px; left:420px;'><div id='msl2'>\"+txt+\"</div></div>\";\x0D\x0A\
			\x0D\x0A\
";

static const char HttpScriptLogic_4[]="\
	txt=txtA.replace(\"n_s_SWX \", \"n_s_SW\"+i+\"b\");   txt=txt.replace(\"'\"+tabSelB[i-1]+\"'         \", \"'\"+tabSelB[i-1]+\"' selected\");   k=484+(i-1)*24; document.getElementById(\"tu_sel\"+i+\"b\").innerHTML=\"<div class='pss' style='top:\"+k+\"px; left:190px;'><div id='msl0'>\"+txt+\"</div></div>\";\x0D\x0A\
	txt=txtD.replace(\"n_s_OLX \", \"n_s_OL\"+i+\"b\");   txt=txt.replace(\"'\"+tabSelIB[i-1]+\"'         \", \"'\"+tabSelIB[i-1]+\"' selected\"); k=484+(i-1)*24; document.getElementById(\"tu_selI\"+i+\"b\").innerHTML=\"<div class='pss' style='top:\"+k+\"px; left:420px;'><div id='msl2'>\"+txt+\"</div></div>\";\x0D\x0A\
			\x0D\x0A\
	txt=txtA.replace(\"n_s_SWX \", \"n_s_SW\"+i+\"c\");   txt=txt.replace(\"'\"+tabSelC[i-1]+\"'         \", \"'\"+tabSelC[i-1]+\"' selected\");   k=764+(i-1)*24; document.getElementById(\"tu_sel\"+i+\"c\").innerHTML=\"<div class='pss' style='top:\"+k+\"px; left:190px;'><div id='msl0'>\"+txt+\"</div></div>\";\x0D\x0A\
	txt=txtD.replace(\"n_s_OLX \", \"n_s_OL\"+i+\"c\");   txt=txt.replace(\"'\"+tabSelIC[i-1]+\"'         \", \"'\"+tabSelIC[i-1]+\"' selected\"); k=764+(i-1)*24; document.getElementById(\"tu_selI\"+i+\"c\").innerHTML=\"<div class='pss' style='top:\"+k+\"px; left:420px;'><div id='msl2'>\"+txt+\"</div></div>\";\x0D\x0A\
			\x0D\x0A\
	txt=txtA.replace(\"n_s_SWX \", \"n_s_SW\"+i+\"d\");   txt=txt.replace(\"'\"+tabSelD[i-1]+\"'         \", \"'\"+tabSelD[i-1]+\"' selected\");   k=1044+(i-1)*24; document.getElementById(\"tu_sel\"+i+\"d\").innerHTML=\"<div class='pss' style='top:\"+k+\"px; left:190px;'><div id='msl0'>\"+txt+\"</div></div>\";\x0D\x0A\
	txt=txtD.replace(\"n_s_OLX \", \"n_s_OL\"+i+\"d\");   txt=txt.replace(\"'\"+tabSelID[i-1]+\"'         \", \"'\"+tabSelID[i-1]+\"' selected\"); k=1044+(i-1)*24; document.getElementById(\"tu_selI\"+i+\"d\").innerHTML=\"<div class='pss' style='top:\"+k+\"px; left:420px;'><div id='msl2'>\"+txt+\"</div></div>\";\x0D\x0A\
			\x0D\x0A\
 }\x0D\x0A\
 for(i=1;i<5;i++)\x0D\x0A\
 {\x0D\x0A\
	txt=txtB.replace(\"n_s_SPX \", \"n_s_SP\"+i+\"e\");   txt=txt.replace(\"'\"+tabSelE[i-1]+\"'         \", \"'\"+tabSelE[i-1]+\"' selected\");   k=532+(i-1)*24; document.getElementById(\"tu_sel\"+i+\"e\").innerHTML=\"<div class='pss' style='top:\"+k+\"px; left:778px;'><div id='msl3'>\"+txt+\"</div></div>\";\x0D\x0A\
	txt=txtD.replace(\"n_s_OLX \", \"n_s_OL\"+i+\"e\");   txt=txt.replace(\"'\"+tabSelIE[i-1]+\"'         \", \"'\"+tabSelIE[i-1]+\"' selected\"); k=532+(i-1)*24; document.getElementById(\"tu_selI\"+i+\"e\").innerHTML=\"<div class='pss' style='top:\"+k+\"px; left:920px;'><div id='msl2'>\"+txt+\"</div></div>\";\x0D\x0A\
			\x0D\x0A\
	txt=txtB.replace(\"n_s_SPX \", \"n_s_SP\"+i+\"f\");   txt=txt.replace(\"'\"+tabSelF[i-1]+\"'         \", \"'\"+tabSelF[i-1]+\"' selected\");   k=812+(i-1)*24; document.getElementById(\"tu_sel\"+i+\"f\").innerHTML=\"<div class='pss' style='top:\"+k+\"px; left:778px;'><div id='msl3'>\"+txt+\"</div></div>\";\x0D\x0A\
	txt=txtD.replace(\"n_s_OLX \", \"n_s_OL\"+i+\"f\");   txt=txt.replace(\"'\"+tabSelIF[i-1]+\"'         \", \"'\"+tabSelIF[i-1]+\"' selected\"); k=812+(i-1)*24; document.getElementById(\"tu_selI\"+i+\"f\").innerHTML=\"<div class='pss' style='top:\"+k+\"px; left:920px;'><div id='msl2'>\"+txt+\"</div></div>\";\x0D\x0A\
 }\x0D\x0A\
 for(i=1;i<3;i++)\x0D\x0A\
 {\x0D\x0A\
	txt=txtC.replace(\"n_s_SPX \", \"n_s_SP\"+i+\"g\");   txt=txt.replace(\"'\"+tabSelG[i-1]+\"'         \", \"'\"+tabSelG[i-1]+\"' selected\");   k=696+(i-1)*24; document.getElementById(\"tu_sel\"+i+\"g\").innerHTML=\"<div class='pss' style='top:\"+k+\"px; left:1278px;'><div id='msl3'>\"+txt+\"</div></div>\";\x0D\x0A\
	txt=txtD.replace(\"n_s_OLX \", \"n_s_OL\"+i+\"g\");   txt=txt.replace(\"'\"+tabSelIG[i-1]+\"'         \", \"'\"+tabSelIG[i-1]+\"' selected\"); k=696+(i-1)*24; document.getElementById(\"tu_selI\"+i+\"g\").innerHTML=\"<div class='pss' style='top:\"+k+\"px; left:1420px;'><div id='msl2'>\"+txt+\"</div></div>\";\x0D\x0A\
 }\x0D\x0A\
 \x0D\x0A\
 \x0D\x0A\
    } \x0D\x0A\ 
\x0D\x0A\
 }	\x0D\x0A\  
\x0D\x0A\
</script>\x0D\x0A\
\x0D\x0A\
</html>\x0D\x0A\
\x0D\x0A\
";
/*
static const char HttpScriptLogic_3[]="\
\x0D\x0A\
 function loadXMLDoc()\x0D\x0A\
 { \x0D\x0A\
   if(stopp==0)\x0D\x0A\
   { \x0D\x0A\
      stopp=1;\x0D\x0A\
	  txtB=\"<select name='SigPoX ' ><option value='0'          >--- </option><option value='1'          >Sygnal A</option><option value='2'          >Sygnal B</option><option value='3'          >Sygnal C</option><option value='4'          >Sygnal D</option></select>\";\x0D\x0A\
      txtC=\"<select name='SigPoX ' ><option value='0'          >--- </option><option value='1'          >Sygnal 1</option><option value='2'          >Sygnal 2</option></select>\";\x0D\x0A\
      txtD=\"<select name='OpLogX ' ><option value='0'          >--- </option><option value='1'          >BUFFER</option><option value='2'          >NOT</option></select>\";\x0D\x0A\
      txtE=\"<select name='OpLogX ' ><option value='0'          >--- </option><option value='1'          >OR</option><option value='2'          >AND</option><option value='3'          >NOR</option><option value='4'          >NAND</option><option value='5'          >XOR</option></select>\";\x0D\x0A\
	  \x0D\x0A\
	  \x0D\x0A\
	  \x0D\x0A\
	txt=txtE.replace(\"OpLogX \", \"OpLog0a\");   txt=txt.replace(\"'\"+tabSelLog1[0]+\"'         \", \"'\"+tabSelLog1[0]+\"' selected\");   document.getElementById(\"tu_sel0a\").innerHTML=\"<div class='pss' style='top:288px; left:510px;'><div id='msl4'>\"+txt+\"</div></div>\";\x0D\x0A\
	txt=txtE.replace(\"OpLogX \", \"OpLog0b\");   txt=txt.replace(\"'\"+tabSelLog1[1]+\"'         \", \"'\"+tabSelLog1[1]+\"' selected\");   document.getElementById(\"tu_sel0b\").innerHTML=\"<div class='pss' style='top:568px; left:510px;'><div id='msl4'>\"+txt+\"</div></div>\";\x0D\x0A\
	txt=txtE.replace(\"OpLogX \", \"OpLog0c\");   txt=txt.replace(\"'\"+tabSelLog1[2]+\"'         \", \"'\"+tabSelLog1[2]+\"' selected\");   document.getElementById(\"tu_sel0c\").innerHTML=\"<div class='pss' style='top:848px; left:510px;'><div id='msl4'>\"+txt+\"</div></div>\";\x0D\x0A\
	txt=txtE.replace(\"OpLogX \", \"OpLog0d\");   txt=txt.replace(\"'\"+tabSelLog1[3]+\"'         \", \"'\"+tabSelLog1[3]+\"' selected\");   document.getElementById(\"tu_sel0d\").innerHTML=\"<div class='pss' style='top:1128px; left:510px;'><div id='msl4'>\"+txt+\"</div></div>\";\x0D\x0A\
			\x0D\x0A\
	txt=txtE.replace(\"OpLogX \", \"OpLog0e\");   txt=txt.replace(\"'\"+tabSelLog2[0]+\"'         \", \"'\"+tabSelLog2[0]+\"' selected\");   document.getElementById(\"tu_sel0e\").innerHTML=\"<div class='pss' style='top:568px; left:1010px;'><div id='msl4'>\"+txt+\"</div></div>\";\x0D\x0A\
	txt=txtE.replace(\"OpLogX \", \"OpLog0f\");   txt=txt.replace(\"'\"+tabSelLog2[1]+\"'         \", \"'\"+tabSelLog2[1]+\"' selected\");   document.getElementById(\"tu_sel0f\").innerHTML=\"<div class='pss' style='top:848px; left:1010px;'><div id='msl4'>\"+txt+\"</div></div>\";\x0D\x0A\
			\x0D\x0A\
	txt=txtE.replace(\"OpLogX \", \"OpLog0g\");   txt=txt.replace(\"'\"+tabSelLog3[0]+\"'         \", \"'\"+tabSelLog3[0]+\"' selected\");   document.getElementById(\"tu_sel0g\").innerHTML=\"<div class='pss' style='top:708px; left:1510px;'><div id='msl4'>\"+txt+\"</div></div>\";\x0D\x0A\
			\x0D\x0A\
	document.getElementById(\"tu_selWy\").innerHTML=\"<div class='pss' style='top:208px; left:1130px;'><div id='msl5'>\"+txtWy+\"</div></div>\";\x0D\x0A\
			\x0D\x0A\
			\x0D\x0A\
 for(i=1;i<9;i++)\x0D\x0A\
 {\x0D\x0A\
	txt=txtA.replace(\"SigWeX \", \"SigWe\"+i+\"a\");   txt=txt.replace(\"'\"+tabSelA[i-1]+\"'         \", \"'\"+tabSelA[i-1]+\"' selected\");    k=204+(i-1)*24; document.getElementById(\"tu_sel\"+i+\"a\").innerHTML=\"<div class='pss' style='top:\"+k+\"px; left:190px;'><div id='msl0'>\"+txt+\"</div></div>\";\x0D\x0A\
	txt=txtD.replace(\"OpLogX \", \"OpLog\"+i+\"a\");   txt=txt.replace(\"'\"+tabSelIA[i-1]+\"'         \", \"'\"+tabSelIA[i-1]+\"' selected\");  k=204+(i-1)*24; document.getElementById(\"tu_selI\"+i+\"a\").innerHTML=\"<div class='pss' style='top:\"+k+\"px; left:420px;'><div id='msl2'>\"+txt+\"</div></div>\";\x0D\x0A\
			\x0D\x0A\
";

static const char HttpScriptLogic_4[]="\
	txt=txtA.replace(\"SigWeX \", \"SigWe\"+i+\"b\");   txt=txt.replace(\"'\"+tabSelB[i-1]+\"'         \", \"'\"+tabSelB[i-1]+\"' selected\");   k=484+(i-1)*24; document.getElementById(\"tu_sel\"+i+\"b\").innerHTML=\"<div class='pss' style='top:\"+k+\"px; left:190px;'><div id='msl0'>\"+txt+\"</div></div>\";\x0D\x0A\
	txt=txtD.replace(\"OpLogX \", \"OpLog\"+i+\"b\");   txt=txt.replace(\"'\"+tabSelIB[i-1]+\"'         \", \"'\"+tabSelIB[i-1]+\"' selected\"); k=484+(i-1)*24; document.getElementById(\"tu_selI\"+i+\"b\").innerHTML=\"<div class='pss' style='top:\"+k+\"px; left:420px;'><div id='msl2'>\"+txt+\"</div></div>\";\x0D\x0A\
			\x0D\x0A\
	txt=txtA.replace(\"SigWeX \", \"SigWe\"+i+\"c\");   txt=txt.replace(\"'\"+tabSelC[i-1]+\"'         \", \"'\"+tabSelC[i-1]+\"' selected\");   k=764+(i-1)*24; document.getElementById(\"tu_sel\"+i+\"c\").innerHTML=\"<div class='pss' style='top:\"+k+\"px; left:190px;'><div id='msl0'>\"+txt+\"</div></div>\";\x0D\x0A\
	txt=txtD.replace(\"OpLogX \", \"OpLog\"+i+\"c\");   txt=txt.replace(\"'\"+tabSelIC[i-1]+\"'         \", \"'\"+tabSelIC[i-1]+\"' selected\"); k=764+(i-1)*24; document.getElementById(\"tu_selI\"+i+\"c\").innerHTML=\"<div class='pss' style='top:\"+k+\"px; left:420px;'><div id='msl2'>\"+txt+\"</div></div>\";\x0D\x0A\
			\x0D\x0A\
	txt=txtA.replace(\"SigWeX \", \"SigWe\"+i+\"d\");   txt=txt.replace(\"'\"+tabSelD[i-1]+\"'         \", \"'\"+tabSelD[i-1]+\"' selected\");   k=1044+(i-1)*24; document.getElementById(\"tu_sel\"+i+\"d\").innerHTML=\"<div class='pss' style='top:\"+k+\"px; left:190px;'><div id='msl0'>\"+txt+\"</div></div>\";\x0D\x0A\
	txt=txtD.replace(\"OpLogX \", \"OpLog\"+i+\"d\");   txt=txt.replace(\"'\"+tabSelID[i-1]+\"'         \", \"'\"+tabSelID[i-1]+\"' selected\"); k=1044+(i-1)*24; document.getElementById(\"tu_selI\"+i+\"d\").innerHTML=\"<div class='pss' style='top:\"+k+\"px; left:420px;'><div id='msl2'>\"+txt+\"</div></div>\";\x0D\x0A\
			\x0D\x0A\
 }\x0D\x0A\
 for(i=1;i<5;i++)\x0D\x0A\
 {\x0D\x0A\
	txt=txtB.replace(\"SigPoX \", \"SigPo\"+i+\"e\");   txt=txt.replace(\"'\"+tabSelE[i-1]+\"'         \", \"'\"+tabSelE[i-1]+\"' selected\");   k=532+(i-1)*24; document.getElementById(\"tu_sel\"+i+\"e\").innerHTML=\"<div class='pss' style='top:\"+k+\"px; left:778px;'><div id='msl3'>\"+txt+\"</div></div>\";\x0D\x0A\
	txt=txtD.replace(\"OpLogX \", \"OpLog\"+i+\"e\");   txt=txt.replace(\"'\"+tabSelIE[i-1]+\"'         \", \"'\"+tabSelIE[i-1]+\"' selected\"); k=532+(i-1)*24; document.getElementById(\"tu_selI\"+i+\"e\").innerHTML=\"<div class='pss' style='top:\"+k+\"px; left:920px;'><div id='msl2'>\"+txt+\"</div></div>\";\x0D\x0A\
			\x0D\x0A\
	txt=txtB.replace(\"SigPoX \", \"SigPo\"+i+\"f\");   txt=txt.replace(\"'\"+tabSelF[i-1]+\"'         \", \"'\"+tabSelF[i-1]+\"' selected\");   k=812+(i-1)*24; document.getElementById(\"tu_sel\"+i+\"f\").innerHTML=\"<div class='pss' style='top:\"+k+\"px; left:778px;'><div id='msl3'>\"+txt+\"</div></div>\";\x0D\x0A\
	txt=txtD.replace(\"OpLogX \", \"OpLog\"+i+\"f\");   txt=txt.replace(\"'\"+tabSelIF[i-1]+\"'         \", \"'\"+tabSelIF[i-1]+\"' selected\"); k=812+(i-1)*24; document.getElementById(\"tu_selI\"+i+\"f\").innerHTML=\"<div class='pss' style='top:\"+k+\"px; left:920px;'><div id='msl2'>\"+txt+\"</div></div>\";\x0D\x0A\
 }\x0D\x0A\
 for(i=1;i<3;i++)\x0D\x0A\
 {\x0D\x0A\
	txt=txtC.replace(\"SigPoX \", \"SigPo\"+i+\"g\");   txt=txt.replace(\"'\"+tabSelG[i-1]+\"'         \", \"'\"+tabSelG[i-1]+\"' selected\");   k=696+(i-1)*24; document.getElementById(\"tu_sel\"+i+\"g\").innerHTML=\"<div class='pss' style='top:\"+k+\"px; left:1278px;'><div id='msl3'>\"+txt+\"</div></div>\";\x0D\x0A\
	txt=txtD.replace(\"OpLogX \", \"OpLog\"+i+\"g\");   txt=txt.replace(\"'\"+tabSelIG[i-1]+\"'         \", \"'\"+tabSelIG[i-1]+\"' selected\"); k=696+(i-1)*24; document.getElementById(\"tu_selI\"+i+\"g\").innerHTML=\"<div class='pss' style='top:\"+k+\"px; left:1420px;'><div id='msl2'>\"+txt+\"</div></div>\";\x0D\x0A\
 }\x0D\x0A\
 \x0D\x0A\
 \x0D\x0A\
    } \x0D\x0A\ 
\x0D\x0A\
 }	\x0D\x0A\
\x0D\x0A\
</script>\x0D\x0A\
\x0D\x0A\
</html>\x0D\x0A\
\x0D\x0A\
";
*/
#define HTTP_UI_VERSION "11"
static const char HttpMenu[]="\
<body bgcolor=\"000000\">\x0D\x0A\
\x0D\x0A\
<table><tr><td>\x0D\x0A\
	 <div class='menu'>\x0D\x0A\
     <small style=\"color:#aaa;font:12px Arial\">UI " HTTP_UI_VERSION "</small><span id=\"device-id\" hidden>v_nrident       </span>\x0D\x0A\
	</div>\x0D\x0A\
	<br>\x0D\x0A\
	</td>\x0D\x0A\
	<td width=\"10px\"></td>\x0D\x0A\
	<td><button class=\"n\">v_gdz&nbsp;&nbsp;v_date  </button></td>\x0D\x0A\
	<td width=\"10px\"></td>\x0D\x0A\
	<td><button class=\"n\">GSM:&nbsp;v_zasgsm%</button></td>\x0D\x0A\
	<td width=\"10px\"></td>\x0D\x0A\
	<td>v_czolinforej                                                              </td>\x0D\x0A\
	</tr></table>\x0D\x0A\            
\x0D\x0A\
<form method=\"get\" action=\"lpc.cgi/A117\" data-ajax=\"false\">\x0D\x0A\
\x0D\x0A\		
";


static const char HttpMenu2[]="\
<body bgcolor=\"000000\">\x0D\x0A\
\x0D\x0A\
<table><tr><td>\x0D\x0A\
	 <div class='menu'>\x0D\x0A\
     <small style=\"color:#aaa;font:12px Arial\">UI " HTTP_UI_VERSION "</small><span id=\"device-id\" hidden>v_nrident       </span>\x0D\x0A\
	</div>\x0D\x0A\
	<br>\x0D\x0A\
	</td>\x0D\x0A\
	<td width=\"10px\"></td>\x0D\x0A\
    <td><button class=\"n\"><div id=\"tu_zgr\"> Trwa analiza danych ... </div></button></td>\x0D\x0A\
	<td width=\"10px\"></td>\x0D\x0A\
	<td><button class=\"n\"><div id=\"tu_gsm\"> -- </div></button></td>\x0D\x0A\
	<td width=\"10px\"></td>\x0D\x0A\
	<td>v_czolinforej                                                              </td>\x0D\x0A\
	</tr></table>\x0D\x0A\
\x0D\x0A\
";


static const char HttpUpload_1[]="\
 <!DOCTYPE html PUBLIC \"-//WAPFORUM//DTD XHTML Mobile 1.2//EN\"\"http://www.openmobilealliance.org/tech/DTD/xhtml-mobile12.dtd\">\x0D\x0A\
 <html>\x0D\x0A\
 <head>\x0D\x0A\
 <meta name=\"handheldFriendly\" content=\"true\" />\x0D\x0A\
 <link rel=\"shortcut icon\" href=\"data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAABAAAAAQCAIAAACQkWg2AAAABGdBTUEAALGPC/xhBQAAACRJREFUOE9jZGj4z0AaAGogCZGmGuQckowf1UBkcI0GKxEBBQA55GigBl4jdAAAAABJRU5ErkJggg==\">\x0D\x0A\
 </head>\x0D\x0A\
 ";

static const char HttpUpload_2[]="\
 <script>\x0D\x0A\
 !function(n){\"use strict\";function t(n,t){var r=(65535&n)+(65535&t);return(n>>16)+(t>>16)+(r>>16)<<16|65535&r}function r(n,t){return n<<t|n>>>32-t}function e(n,e,o,u,c,f){return t(r(t(t(e,n),t(u,f)),c),o)}function o(n,t,r,o,u,c,f){return e(t&r|~t&o,n,t,u,c,f)}function u(n,t,r,o,u,c,f){return e(t&o|r&~o,n,t,u,c,f)}function c(n,t,r,o,u,c,f){return e(t^r^o,n,t,u,c,f)}function f(n,t,r,o,u,c,f){return e(r^(t|~o),n,t,u,c,f)}function i(n,r){n[r>>5]|=128<<r%32,n[14+(r+64>>>9<<4)]=r;var e,i,a,d,h,l=1732584193,g=-271733879,v=-1732584194,m=271733878;for(e=0;e<n.length;e+=16)i=l,a=g,d=v,h=m,g=f(g=f(g=f(g=f(g=c(g=c(g=c(g=c(g=u(g=u(g=u(g=u(g=o(g=o(g=o(g=o(g,v=o(v,m=o(m,l=o(l,g,v,m,n[e],7,-680876936),g,v,n[e+1],12,-389564586),l,g,n[e+2],17,606105819),m,l,n[e+3],22,-1044525330),v=o(v,m=o(m,l=o(l,g,v,m,n[e+4],7,-176418897),g,v,n[e+5],12,1200080426),l,g,n[e+6],17,-1473231341),m,l,n[e+7],22,-45705983),v=o(v,m=o(m,l=o(l,g,v,m,n[e+8],7,1770035416),g,v,n[e+9],12,-1958414417),l,g,n[e+10],17,-42063),m,l,n[e+11],22,-1990404162),v=o(v,m=o(m,l=o(l,g,v,m,n[e+12],7,1804603682),g,v,n[e+13],12,-40341101),l,g,n[e+14],17,-1502002290),m,l,n[e+15],22,1236535329),v=u(v,m=u(m,l=u(l,g,v,m,n[e+1],5,-165796510),g,v,n[e+6],9,-1069501632),l,g,n[e+11],14,643717713),m,l,n[e],20,-373897302),v=u(v,m=u(m,l=u(l,g,v,m,n[e+5],5,-701558691),g,v,n[e+10],9,38016083),l,g,n[e+15],14,-660478335),m,l,n[e+4],20,-405537848),v=u(v,m=u(m,l=u(l,g,v,m,n[e+9],5,568446438),g,v,n[e+14],9,-1019803690),l,g,n[e+3],14,-187363961),m,l,n[e+8],20,1163531501),v=u(v,m=u(m,l=u(l,g,v,m,n[e+13],5,-1444681467),g,v,n[e+2],9,-51403784),l,g,n[e+7],14,1735328473),m,l,n[e+12],20,-1926607734),v=c(v,m=c(m,l=c(l,g,v,m,n[e+5],4,-378558),g,v,n[e+8],11,-2022574463),l,g,n[e+11],16,1839030562),m,l,n[e+14],23,-35309556),v=c(v,m=c(m,l=c(l,g,v,m,n[e+1],4,-1530992060),g,v,n[e+4],11,1272893353),l,g,n[e+7],16,-155497632),m,l,n[e+10],23,-1094730640),v=c(v,m=c(m,l=c(l,g,v,m,n[e+13],4,681279174),g,v,n[e],11,-358537222),l,g,n[e+3],16,-722521979),m,l,n[e+6],23,76029189),v=c(v,m=c(m,l=c(l,g,v,m,n[e+9],4,-640364487),g,v,n[e+12],11,-421815835),l,g,n[e+15],16,530742520),m,l,n[e+2],23,-995338651),v=f(v,m=f(m,l=f(l,g,v,m,n[e],6,-198630844),g,v,n[e+7],10,1126891415),l,g,n[e+14],15,-1416354905),m,l,n[e+5],21,-57434055),v=f(v,m=f(m,l=f(l,g,v,m,n[e+12],6,1700485571),g,v,n[e+3],10,-1894986606),l,g,n[e+10],15,-1051523),m,l,n[e+1],21,-2054922799),v=f(v,m=f(m,l=f(l,g,v,m,n[e+8],6,1873313359),g,v,n[e+15],10,-30611744),l,g,n[e+6],15,-1560198380),m,l,n[e+13],21,1309151649),v=f(v,m=f(m,l=f(l,g,v,m,n[e+4],6,-145523070),g,v,n[e+11],10,-1120210379),l,g,n[e+2],15,718787259),m,l,n[e+9],21,-343485551),l=t(l,i),g=t(g,a),v=t(v,d),m=t(m,h);return[l,g,v,m]}function a(n){var t,r=\"\",e=32*n.length;for(t=0;t<e;t+=8)r+=String.fromCharCode(n[t>>5]>>>t%32&255);return r}function d(n){var t,r=[];for(r[(n.length>>2)-1]=void 0,t=0;t<r.length;t+=1)r[t]=0;var e=8*n.length;for(t=0;t<e;t+=8)r[t>>5]|=(255&n.charCodeAt(t/8))<<t%32;return r}function h(n){return a(i(d(n),8*n.length))}function l(n,t){var r,e,o=d(n),u=[],c=[];for(u[15]=c[15]=void 0,o.length>16&&(o=i(o,8*n.length)),r=0;r<16;r+=1)u[r]=909522486^o[r],c[r]=1549556828^o[r];return e=i(u.concat(d(t)),512+8*t.length),a(i(c.concat(e),640))}function g(n){var t,r,e=\"\";for(r=0;r<n.length;r+=1)t=n.charCodeAt(r),e+=\"0123456789abcdef\".charAt(t>>>4&15)+\"0123456789abcdef\".charAt(15&t);return e}function v(n){return unescape(encodeURIComponent(n))}function m(n){return h(v(n))}function p(n){return g(m(n))}function s(n,t){return l(v(n),v(t))}function C(n,t){return g(s(n,t))}function A(n,t,r){return t?r?s(t,n):C(t,n):r?m(n):p(n)}\"function\"==typeof define&&define.amd?define(function(){return A}):\"object\"==typeof module&&module.exports?module.exports=A:n.md5=A}(this);\x0D\x0A\
 </script>\x0D\x0A\
 ";

static const char HttpUpload_3[]="\
<style>\x0D\x0A\
   #progress_bar {width: 800px; }\x0D\x0A\
  </style>\x0D\x0A\
 <body>\x0D\x0A\
 <br><center>\x0D\x0A\ 
 <div><font size=\"6\" color=\"green\"><b>Wgrywanie Obrazu</b></font></div>\x0D\x0A\ 
 <br><br>\x0D\x0A\
 <input type='file' onchange='openFile(event)'><br><br><br> <br>\x0D\x0A\
 <font size=\"6\" color=\"blue\" id=\"demo\">--</font><font size=\"5\" color=\"black\"> %%%</font>\x0D\x0A\
   <div>\x0D\x0A\
 <p>\x0D\x0A\
  <progress id=\"progress_bar\" max=\"100\" title=\"0\"><span>0</span>%%%</progress>\x0D\x0A\ 
 </p>\x0D\x0A\
 </div><br>\x0D\x0A\
 <br><div id='ser'> </div>\x0D\x0A\
 <br>\x0D\x0A\
 <br>\x0D\x0A\
 <a href=\"obraz\"; return false\"><button type=\"button\">Wyswietl Wgrany Obraz</button></a>\x0D\x0A\
 </center>\x0D\x0A\
 <script type=\"text/javascript\">\x0D\x0A\ 
 var progressBar = document.getElementById('progress_bar');\x0D\x0A\
 function update_progress(newValue){\x0D\x0A\
  progressBar.value = newValue;\x0D\x0A\
  progressBar.title = newValue;\x0D\x0A\
  progressBar.getElementsByTagName('span')[0].textContent = newValue;\x0D\x0A\
 }\x0D\x0A\
 </script>\x0D\x0A\
 <script>\x0D\x0A\
  var text,hold; hold=0; var itx,itx2; itx=0; var buf_md5; var debug,now,now2,i9;\x0D\x0A\
  update_progress(0);\x0D\x0A\
  var myVar = setInterval(markiel, 150     );\x0D\x0A\
  \x0D\x0A\
  var openFile = function(event) {\x0D\x0A\
    var input = event.target;\x0D\x0A\
    var reader = new FileReader();\x0D\x0A\
    reader.onload = function(){  \x0D\x0A\
	var kula_czerw = reader.result; \x0D\x0A\
	if((kula_czerw[1]==\"P\")&&(kula_czerw[2]==\"N\")&&(kula_czerw[3]==\"G\")&&(kula_czerw[4]==\"\\r\")&&(kula_czerw[5]==\"\\n\")&&(kula_czerw[7]==\"\\n\")){if(itx!=-1) itx=1;} else alert(\"Wymagany format pliku PNG\");\x0D\x0A\
	   text = window.btoa(kula_czerw);  //encode base64\x0D\x0A\
    }\x0D\x0A\
    reader.readAsBinaryString(input.files[0]);  \x0D\x0A\
	now= text.length/680;\x0D\x0A\
  }\x0D\x0A\
  \x0D\x0A\
  function markiel()\x0D\x0A\
  {\x0D\x0A\
    if(itx>0)\x0D\x0A\
	{ var gg,enditx; var ss=[];\x0D\x0A\
     var xmlhttp;  \x0D\x0A\
    xmlhttp=new XMLHttpRequest();\x0D\x0A\
	if(hold==0){\x0D\x0A\
	if(itx==1){ now2=0;i9=0;}\x0D\x0A\
	if(((text.length-680*(itx-1))/680)>1)\x0D\x0A\
	{ if(text.length>v_SizeImg){ alert(\"ZA DUZY PLIK !!!\"); itx=-1; }\x0D\x0A\
		gg=text[0+680*(itx-1)];   for(i=1;i<680;i++) gg+=text[i+680*(itx-1)];\x0D\x0A\
		\x0D\x0A\
       var data = new FormData(); \x0D\x0A\
        data.append(\"file\", gg);\x0D\x0A\
        buf_md5=md5(gg);\x0D\x0A\
        if(itx==1) ss=\"uploader.php_Start_\"+itx+\"_\"+\"*680\"+\"_\"+buf_md5;\x0D\x0A\
	    else ss=\"uploader.php_\"+itx+\"_\"+\"*680\"+\"_\"+buf_md5;\x0D\x0A\
	    xmlhttp.open(\"POST\", ss);\x0D\x0A\
        xmlhttp.send(data);hold=1; now2+=680; now=(now2*100)/text.length; for(i9=0;i9<now;i9++); document.getElementById(\"demo\").innerHTML=i9;\x0D\x0A\
	}\x0D\x0A\
	else if( (((text.length-680*(itx-1))/680)>0)&&(((text.length-680*(itx-1))/680)<1) )\x0D\x0A\
    {\x0D\x0A\
		gg=text[0+680*(itx-1)];   for(i=1;i<(text.length-680*(itx-1));i++) gg+=text[i+680*(itx-1)];\x0D\x0A\
		enditx=(text.length-680*(itx-1));\x0D\x0A\
       var data = new FormData();\x0D\x0A\
        data.append(\"file\", gg);\x0D\x0A\
	    buf_md5=md5(gg);\x0D\x0A\
        ss=\"uploader.php_End_\"+itx+\"_\"+\"*\"+enditx+\"_\"+buf_md5;\x0D\x0A\
        xmlhttp.open(\"POST\", ss);\x0D\x0A\
        xmlhttp.send(data);hold=1; now2+=enditx; now=(now2*100)/text.length; for(i9=0;i9<now;i9++);  document.getElementById(\"demo\").innerHTML=i9;\x0D\x0A\
	}\x0D\x0A\
    }\x0D\x0A\
    xmlhttp.onreadystatechange=function()\x0D\x0A\
    { if (xmlhttp.readyState==4 && xmlhttp.status==200)\x0D\x0A\
      {  hold=0;\x0D\x0A\
		 \x0D\x0A\
		 if(((text.length-680*(itx-1))/680)<1){\x0D\x0A\
		 document.getElementById(\"ser\").innerHTML=\"<font size='6' color='blue'>Obraz wgrany pomyslnie</font>\";} \x0D\x0A\
		 itx++;	 \x0D\x0A\
		 update_progress(i9);\x0D\x0A\
	  }\x0D\x0A\
    }\x0D\x0A\
	}\x0D\x0A\
  }\x0D\x0A\
</script>\x0D\x0A\
\x0D\x0A\
</body>\x0D\x0A\
 </html>\x0D\x0A\
";


static const char HttpMapaLora_1[]="\
 <!DOCTYPE html PUBLIC \"-//WAPFORUM//DTD XHTML Mobile 1.2//EN\"\"http://www.openmobilealliance.org/tech/DTD/xhtml-mobile12.dtd\">\x0D\x0A\
 <html>\x0D\x0A\
 <head>\x0D\x0A\
 <meta name=\"handheldFriendly\" content=\"true\" />\x0D\x0A\
 <link rel=\"shortcut icon\" href=\"data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAABAAAAAQCAIAAACQkWg2AAAABGdBTUEAALGPC/xhBQAAACRJREFUOE9jZGj4z0AaAGogCZGmGuQckowf1UBkcI0GKxEBBQA55GigBl4jdAAAAABJRU5ErkJggg==\">\x0D\x0A\
 </head>\x0D\x0A\
 <body>\x0D\x0A\
 <center><table><tr><td><font size='6' color='white'>.</font></td><td width=\"200px\"></td><td><font size='6' color='white'>.</font></td></tr></table></center>\x0D\x0A\
 <div id=\"tu_menu\"><center><font size=\"5\" color=\"blue\">Wgrywam obraz ... prosze czekac</font></center></div>\x0D\x0A\
 <div style=\"position: relative; width: v_resX px; height: v_resY px;\">\x0D\x0A\
 <img src=\"data:image/png;base64,";

static const char HttpMapaLora_2[]="\" width=\"v_resX\" height=\"v_resY\">\x0D\x0A\
 \x0D\x0A\
 <div id=\"tu_napa03\"></div>\x0D\x0A\
 <div id=\"tu_napa04\"></div>\x0D\x0A\
 <div id=\"tu_napa05\"></div>\x0D\x0A\
 <div id=\"tu_napa06\"></div>\x0D\x0A\
 <div id=\"tu_napa07\"></div>\x0D\x0A\
 <div id=\"tu_napa08\"></div>\x0D\x0A\
 <div id=\"tu_napa09\"></div>\x0D\x0A\
 <div id=\"tu_napa010\"></div>\x0D\x0A\
 <div id=\"tu_napa011\"></div>\x0D\x0A\
 <div id=\"tu_napa012\"></div>\x0D\x0A\
 <div id=\"tu_napa013\"></div>\x0D\x0A\
 <div id=\"tu_napa014\"></div>\x0D\x0A\
 <div id=\"tu_napa015\"></div>\x0D\x0A\
 <div id=\"tu_napa016\"></div>\x0D\x0A\
 <div id=\"tu_napa017\"></div>\x0D\x0A\
 <div id=\"tu_napa018\"></div>\x0D\x0A\
 <div id=\"tu_napa019\"></div>\x0D\x0A\
 <div id=\"tu_napa020\"></div>\x0D\x0A\
 <div id=\"tu_napa021\"></div>\x0D\x0A\
 <div id=\"tu_napa022\"></div>\x0D\x0A\
 </body>\x0D\x0A\
 \x0D\x0A\
 \x0D\x0A\
 <script>\x0D\x0A\
 var nr_pwm; var val_pwm; var i,j,wst;  var txt=[],b; var ii1,ii2;  ii1=0;  ii2=0;\x0D\x0A\
 var _IleLor; _IleLor=v_ilelor;     \x0D\x0A\
 var itx=[];\x0D\x0A\
 var x=[],y=[]; for(i=0;i<(_IleLor+1);i++){ itx[i]=0; x[i]=0;y[i]=0;}\x0D\x0A\
 wst=0;\x0D\x0A\
 var now=0;void setInterval(function(){now++;if(now==2){wst=0;}},500);\x0D\x0A\
 \x0D\x0A\
 var myVar = setInterval(loadXMLDoc, 1000       );\x0D\x0A\			
 var txt=[];\x0D\x0A\
 var txt1=[];\x0D\x0A\
 var txt2=[];\x0D\x0A\
 var txt3=[];\x0D\x0A\
 var txt4=[];\x0D\x0A\
 var txt5=[];\x0D\x0A\
 var ccol=[];\x0D\x0A\
 \x0D\x0A\
 ";

static const char HttpMapaLora_3[]="\
 for(i=1;i<(_IleLor+1);i++)\x0D\x0A\
 {\x0D\x0A\
	if(itx[i]==1)\x0D\x0A\
    {\x0D\x0A\
         txt4[0]=3+(i-1);\x0D\x0A\
	     txt5=\"tu_napa0\"+txt4[0];\x0D\x0A\ 
		 txt4[0]=i;\x0D\x0A\
		 txt3=\"tu_xxx\"+txt4[0];\x0D\x0A\ 
	     document.getElementById(txt5).innerHTML=\"<div style='position:absolute; left:\"+x[i]+\"px; top:\"+y[i]+\"px;'><table border='1' width='90px' height='55px'><tbody bgcolor='#EEE'><tr><td><div id=\"+txt3+\"></div></td></tr></tbody></table></div>\";\x0D\x0A\
	}\x0D\x0A\
 }\x0D\x0A\	
 function showCursorPos(e){\x0D\x0A\
 if (!e) e = event;\x0D\x0A\
 b = document.documentElement;\x0D\x0A\
// b = document.body;  //dla Safari\x0D\x0A\
 x[0] = e.clientX + b.scrollLeft - 20;\x0D\x0A\
 y[0] = e.clientY + b.scrollTop - 75;\x0D\x0A\
 \x0D\x0A\
 if( ((x[0]>0)&&(x[0]<v_resX)) && ((y[0]>0)&&(y[0]<v_resY)) )\x0D\x0A\
 {\x0D\x0A\
	j=0;\x0D\x0A\
	for(i=1;i<(_IleLor+1);i++)\x0D\x0A\
	{\x0D\x0A\
       if( ((x[0]<x[i]+65)&&(x[0]>x[i]-10)) && ((y[0]<y[i]+25)&&(y[0]>y[i]-20)) )\x0D\x0A\
	   {\x0D\x0A\
	      txt4[0]=3+(i-1);\x0D\x0A\
		  txt5=\"tu_napa0\"+txt4[0];\x0D\x0A\
		  document.getElementById(txt5).innerHTML=\"\";   x[i]=0; y[i]=0;    if(itx[i]>0) itx[i]--;\x0D\x0A\
		  i=_IleLor+1;  j=1;\x0D\x0A\
	   }	\x0D\x0A\
	}\x0D\x0A\
	if(j==0)\x0D\x0A\
	{\x0D\x0A\
	   for(i=1;i<(_IleLor+1);i++)\x0D\x0A\   
       {\x0D\x0A\
		  if(itx[i]==0)\x0D\x0A\
	      {\x0D\x0A\
	         x[i] = e.clientX + b.scrollLeft - 20;    itx[i]=1;\x0D\x0A\
             y[i] = e.clientY + b.scrollTop - 75;\x0D\x0A\
             txt4[0]=3+(i-1);\x0D\x0A\
		     txt5=\"tu_napa0\"+txt4[0];\x0D\x0A\ 
			 txt4[0]=i;\x0D\x0A\
			 txt3=\"tu_xxx\"+txt4[0];\x0D\x0A\ 
		     document.getElementById(txt5).innerHTML=\"<div style='position:absolute; left:\"+x[i]+\"px; top:\"+y[i]+\"px;'><table border='1' width='80px' height='55px'><tbody bgcolor='#EEE'><tr><td><div id=\"+txt3+\"></div></td></tr></tbody></table></div>\";\x0D\x0A\
	         i=_IleLor+1;\x0D\x0A\
		  }\x0D\x0A\
	   }\x0D\x0A\	  
	}\x0D\x0A\
 }\x0D\x0A\
  }\x0D\x0A\
 onload = function() {\x0D\x0A\
 document.onmousedown = showCursorPos\x0D\x0A\
  }\x0D\x0A\
 \x0D\x0A\
";

static const char HttpMapaLora_4[]="\		
 function loadXMLDoc()\x0D\x0A\
 { now=0;\x0D\x0A\
   var xmlhttp;\x0D\x0A\
   if (window.XMLHttpRequest) xmlhttp=new XMLHttpRequest();\x0D\x0A\
   else xmlhttp=new ActiveXObject(\"Microsoft.XMLHTTP\");\x0D\x0A\
   xmlhttp.onreadystatechange=function()\x0D\x0A\
   { if (xmlhttp.readyState==4 && xmlhttp.status==200)\x0D\x0A\
     {\x0D\x0A\
       txt=xmlhttp.responseText;\x0D\x0A\
	   for(i=1;i<(_IleLor+1);i++)\x0D\x0A\
	   {\x0D\x0A\
		 if(txt[5*i+(i-1)]=='1') txt5=\"red\"\;else txt5=\"purple\";\x0D\x0A\   
	     if(itx[i]==1) document.getElementById(\"tu_xxx\"+i+\"\").innerHTML=\"Czujnik \"+i+\"<br><font size='4' color='\"+txt5+\"'><b>\"+txt[0+(i-1)*6]+txt[1+(i-1)*6]+txt[2+(i-1)*6]+txt[3+(i-1)*6]+txt[4+(i-1)*6]+\" °C</b></font>\";\x0D\x0A\		   	    
	   }\x0D\x0A\
  }}\x0D\x0A\
 txt5=\"/SensLora.txt_\";\x0D\x0A\
 for(i=1;i<(_IleLor+1);i++) txt5=txt5+x[i]+\"_\"+y[i]+\"_\";\x0D\x0A\
 xmlhttp.open(\"GET\",txt5, true);\x0D\x0A\
 xmlhttp.send();\x0D\x0A\
 }\x0D\x0A\ 
 </script>\x0D\x0A\
 <script>\x0D\x0A\
 var tyt=[];   tyt[0]=\"   \";\x0D\x0A\
 document.getElementById(\"tu_menu\").innerHTML=tyt;\x0D\x0A\
 </script>\x0D\x0A\
 </html>\x0D\x0A\
";

//static const char HttpImg[]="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";




char *HttpFormData(int page, int fragment);
static const char HttpRotSettings[]="<table><tr>\r\n <td><td width=\"100px\"></td><td><div id=\"mainselection\"><select name=\"n_s_Rot_dob_001\" ><option value=\"00\"          > -- </option><option value=\"01\"          >1 doba</option><option value=\"02\"          >2 doby</option><option value=\"03\"          >3 doby</option><option value=\"04\"          >4 doby</option><option value=\"05\"          >5 dob</option><option value=\"06\"          >6 dob</option><option value=\"07\"          >7 dob</option></select></div></td>\r\n <td><td width=\"40px\"></td><td><input type=\"text\" class=\"textbox\" style=\"width:50px;\" name=\"n_s_Rot_int_001\" size=\"5\" maxlength=\"5\" value=\"00:01\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\"><font class=\"css-font-style2\">g:m</font></td>\r\n</tr></table> \r\n<table><tr>\r\n <td><font class=\"css-font-style2\">odmierzany od godziny</font></td>\r\n<td width=\"20px\"></td><td><input type=\"text\" class=\"textbox\" style=\"width:50px;\" name=\"n_s_Rot_sta_001\" size=\"5\" maxlength=\"5\" value=\"00:01\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\"><font class=\"css-font-style2\">g:m</font></td>\r\n</tr></table>  <br>\r\n <table><tr>\r\n <td><font class=\"css-font-style2\">Alarmowy prog temperatury</font></td>\r\n<td width=\"5px\"></td><td><input type=\"text\" class=\"textbox\" style=\"width:50px;\" name=\"n_s_Rot_max_001\" size=\"5\" maxlength=\"5\" value=\"+50.0\"  onkeypress=\"return maskujKlawisze(event, '+-.0123456789');\"><font class=\"css-font-style2\">°C</font></td>\r\n</tr></table> \r\n <table><tr>\r\n <td><font class=\"css-font-style2\">prog zatrzymujacy rotacje</font></td>\r\n <td width=\"20px\"></td><td><input type=\"text\" class=\"textbox\" style=\"width:50px;\" name=\"n_s_Rot_min_001\" size=\"5\" maxlength=\"5\" value=\"+50.0\"  onkeypress=\"return maskujKlawisze(event, '+-.0123456789');\"><font class=\"css-font-style2\">°C</font></td>\r\n </tr></table><table><tr>\r\n <td><font class=\"css-font-style2\">o czasie zwloki</font></td>\r\n<td width=\"20px\"></td><td><input type=\"text\" class=\"textbox\" style=\"width:50px;\" name=\"n_s_Rot_rea_001\" size=\"5\" maxlength=\"5\" value=\"00:01\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\"><font class=\"css-font-style2\">m:s</font></td>\r\n</tr></table>\r\n<table><tr>\r\n<td><font class=\"css-font-style2\">i histerezie</font></td>\r\n<td width=\"20px\"></td><td><input type=\"text\" class=\"textbox\" style=\"width:50px;\" name=\"n_s_Rot_hist_001\" size=\"5\" maxlength=\"5\" value=\"+00.5\"  onkeypress=\"return maskujKlawisze(event, '+-.0123456789');\"><font class=\"css-font-style2\">°C</font></td>\r\n</tr></table>\r\n <table><tr><td><font class=\"css-font-style2\">dla czujnika temperatury z portu nr </font><font size=\"5\" color=\"#eeeeee\">1</font><br><font size=\"2\" color=\"#eeeeee\"><b>( port 1&nbsp; nalezy ustawic jako &nbsp;' Temperatura ' )</b></font></td></tr></table><br> \r\n <table><tr><td><font class=\"css-font-style2\">Alarm przekaznikowy z portu nr </font><font size=\"5\" color=\"#eeeeee\">33</font><br><font size=\"2\" color=\"#eeeeee\"><b>( port 33&nbsp; nalezy ustawic jako &nbsp;' Termostat ' )</b></font></td></tr></table> \r\n <br><br><button type=\"submit\" name=\"n_109_zapisz\" class=\"css_button\">Zapisz</button>\r\n</form>\r\n</div></div>\r\n";
static const char HttpStartTT[]="\
\
<div class=\"corner-radius4\" style=\"margin-left: 0px;width: 370px;height: 5430px;\">\x0D\x0A\
<div class=\"corner-radius3\" style=\"margin-left: 10px;width: 340px;height: 5400px;\">\x0D\x0A\
<font class=\"css-font-style\" style=\"font-family: Courier\"><b>Tabela Translacji</b></font><br>\x0D\x0A\
<font class=\"css_list\" style=\"font-family: Courier\"><b> &nbsp;Wej[V]&nbsp;&nbsp;&nbsp;&nbsp;Wyjscie &nbsp;&nbsp;&nbsp;&nbsp;j.m.</b></font><br>\x0D\x0A\
";


#ifdef _Nasze

static const char HttpCzujki[]="\
\x0D\x0A\
<div class=\"corner-radius2\" style=\"margin-left: 0px\">\x0D\x0A\
<div class=\"corner-radius\" style=\"margin-left: 10px\">\x0D\x0A\
\x0D\x0A\
  <font class=\"css-font-style\" style=\"font-family: Courier\"><b>Czujnik          000</b></font><br>\x0D\x0A\
  <font size=\"3\" color=\"#eeeeee\" >-- -- -- -- -- -- - v_xx - -- -- -- -- -- </font><br>\x0D\x0A\
  <input type=\"text\" class=\"textbox\" style=\"width:270px;\" name=\"n_s_Czujki_nazwa_000\" size=\"30\" maxlength=\"30\" value=\"\"                              ><br>\x0D\x0A\
\x0D\x0A\
<font class=\"css-font-style2\">Prog max</font><input type=\"text\" class=\"textbox\" style=\"width:50px;\" name=\"n_s_Czujki_prog_max1_000\" size=\"5\" maxlength=\"5\" value=\"+00.0\"  onkeypress=\"return maskujKlawisze(event, '+-.0123456789');\"> <input type=\"text\" class=\"textbox\" style=\"width:50px;\" name=\"n_s_Czujki_prog_max2_000\" size=\"5\" maxlength=\"5\" value=\"+00.0\"  onkeypress=\"return maskujKlawisze(event, '+-.0123456789');\"><font class=\"css-font-style2\">(q@)</font><br>\x0D\x0A\
<font class=\"css-font-style2\">Prog min </font><input type=\"text\" class=\"textbox\" style=\"width:50px;\" name=\"n_s_Czujki_prog_min1_000\" size=\"5\" maxlength=\"5\" value=\"+00.0\"  onkeypress=\"return maskujKlawisze(event, '+-.0123456789');\"> <input type=\"text\" class=\"textbox\" style=\"width:50px;\" name=\"n_s_Czujki_prog_min2_000\" size=\"5\" maxlength=\"5\" value=\"+00.0\" onkeypress=\"return maskujKlawisze(event, '+-.0123456789');\"><font class=\"css-font-style2\">(q@)</font><br>\x0D\x0A\
\x0D\x0A\
  <font class=\"css-font-style2\">Histereza &nbsp;</font>\x0D\x0A\
  <input type=\"text\" class=\"textbox\" style=\"width:50px;\" name=\"n_s_Czujki_hist_000\" size=\"5\" maxlength=\"5\" value=\"+00.0\" onkeypress=\"return maskujKlawisze(event, '+-.0123456789');\"><font class=\"css-font-style2\">(q@)</font><br>\x0D\x0A\
\x0D\x0A\
  <font class=\"css-font-style2\">Korekta &nbsp;&nbsp;&nbsp;</font>\x0D\x0A\ 
 <input type=\"text\" class=\"textbox\" style=\"width:50px;\" name=\"n_s_Czujki_korekcja_000\" size=\"5\" maxlength=\"5\" value=\"+00.0\" onkeypress=\"return maskujKlawisze(event, '+-.0123456789');\"><font class=\"css-font-style2\">(q@)</font><br>\x0D\x0A\
\x0D\x0A\ 
  <font class=\"css-font-style2\">Czas zwloki</font>\x0D\x0A\
  <input type=\"text\" class=\"textbox\" style=\"width:50px;\" name=\"n_s_Czujki_czas_reak_000\" size=\"5\" maxlength=\"5\" value=\"00:00\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\"><font class=\"css-font-style2\">m:s</font><br>\x0D\x0A\
\x0D\x0A\
</div></div>\x0D\x0A\
";
/* \x0D\x0A\
  <table><tr><td><font class=\"css-font-style2\">Sygnalizacja</font></td><td><div id=\"mainselection\"><select name=\"n_s_Czujki_alarm_pk_000\" ><option value=\"nie\"          >NIE</option><option value=\"tak\"          >TAK</option></select></div></td></tr></table>\x0D\x0A\
  <font class=\"css-font-style2\">dla przekaznika</font>\x0D\x0A\
  <input type=\"text\" class=\"textbox\" name=\"n_s_Czujki_ilosc_alarm_000\" size=\"2\" maxlength=\"2\" value=\"00\"  onkeypress=\"return maskujKlawisze(event, '+-.0123456789');\"><br>\x0D\x0A\
 */

static const char HttpEtr[]="\
<div class=\"corner-radius2\" style=\"margin-left: 0px\">\x0D\x0A\
<div class=\"corner-radius\" style=\"margin-left: 10px\">\x0D\x0A\
 <font class=\"css-font-style\" style=\"font-family: Courier\"><b>Licznik Impulsow 001</b></font><br>\x0D\x0A\
 <font class=\"css-font-style2\">Liczba impulsow rowna: </font><br><input type=\"text\" class=\"textbox\" style=\"width:60px;\" name=\"n_s_Imp_licz_000\" size=\"5\" maxlength=\"5\" value=\"\"       onkeypress=\"return maskujKlawisze(event, '0123456789');\"><br>\x0D\x0A\
 <font class=\"css-font-style2\">odpowiada wartosci: </font><br><input type=\"text\" class=\"textbox\" style=\"width:60px;\" name=\"n_s_Imp_wart_000\" size=\"5\" maxlength=\"5\" value=\"\"       onkeypress=\"return maskujKlawisze(event, '0123456789');\"><br>\x0D\x0A\
 <font class=\"css-font-style2\">wyrazanej w jednostce: </font><br><input type=\"text\" class=\"textbox\" style=\"width:80px;\" name=\"n_s_Imp_jedn_000\" size=\"5\" maxlength=\"5\" value=\"\"      ><br>\x0D\x0A\
 </div></div>\x0D\x0A\
";

static const char HttpWeCyfr[]="\ 
<div class=\"corner-radius2\" style=\"margin-left: 0px; width: 340px; height: 500px;\">\x0D\x0A\
<div class=\"corner-radius\" style=\"margin-left: 10px; width: 310px; height: 470px;\">\x0D\x0A\
  <font class=\"css-font-style\"><b>Wejscie Cyfrowe 000</b></font><br>\x0D\x0A\  
  <input type=\"text\" class=\"textbox\" style=\"width:270px;\" name=\"n_s_WE_nazwa_000\" size=\"30\" maxlength=\"30\" value=\"\"                               ><br>\x0D\x0A\
  <font class=\"css-font-style2\">ON &nbsp;&nbsp;</font><input type=\"text\" class=\"textbox\" style=\"width:200px;\" name=\"n_s_WE_nazwa_zw_000\" size=\"20\" maxlength=\"20\" value=\"\"                      ><br>\x0D\x0A\
  <font class=\"css-font-style2\">OFF </font><input type=\"text\" class=\"textbox\" style=\"width:200px;\" name=\"n_s_WE_nazwa_ro_000\" size=\"20\" maxlength=\"20\" value=\"\"                      ><br>\x0D\x0A\
 <font class=\"css-font-style2\">Czas zwloki</font>\x0D\x0A\
  <input type=\"text\" class=\"textbox\" style=\"width:50px;\" name=\"n_s_WE_czas_reak_000\" size=\"5\" maxlength=\"5\" value=\"00:00\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\"><font class=\"css-font-style2\">m:s</font><br>\x0D\x0A\
  <table><tr><td><font class=\"css-font-style2\">Reaguje na stan </font></td><td><div id=\"mainselection\"><select name=\"n_s_WE_param1_000\" ><option value=\"0\"                >ON,OFF</option><option value=\"1\"                >ON    </option><option value=\"2\"                >OFF   </option></select></div></td></tr></table>\x0D\x0A\
  <font class=\"css-font-style\">Aktywacja Przekaznika</font>\x0D\x0A\
  <table><tr><td><font class=\"css-font-style2\">Zalacz Przekaznik</font></td><td><div id=\"mainselection\"><select name=\"n_s_We_selautowe_000\" >\x0D\x0A\
v_selautowe                                    \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
                                               \x0D\x0A\
 </select></div></td></tr></table>\x0D\x0A\
  <font class=\"css-font-style2\">na czas </font>\x0D\x0A\
  <input type=\"text\" class=\"textbox\" style=\"width:50px;\" name=\"n_s_WE_czas_przyt_000\" size=\"5\" maxlength=\"5\" value=\"00:00\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\"><font class=\"css-font-style2\">m:s</font><br>\x0D\x0A\
</div></div>\x0D\x0A\
";
static const char HttpWeEOL[]="\ 
<div class=\"corner-radius2\" style=\"margin-left: 0px; width: 340px; height: 500px;\">\x0D\x0A\
<div class=\"corner-radius\" style=\"margin-left: 10px; width: 310px; height: 470px;\">\x0D\x0A\
  <font class=\"css-font-style\"><b>Wejscie EOL 000</b></font><br>\x0D\x0A\  
  <input type=\"text\" class=\"textbox\" style=\"width:270px;\" name=\"n_s_WE_nazwa_000\" size=\"30\" maxlength=\"30\" value=\"\"                               ><br>\x0D\x0A\
  <font class=\"css-font-style2\">ON &nbsp;&nbsp;</font><input type=\"text\" class=\"textbox\" style=\"width:200px;\" name=\"n_s_WE_nazwa_zw_000\" size=\"20\" maxlength=\"20\" value=\"\"                      ><br>\x0D\x0A\
  <font class=\"css-font-style2\">OFF </font><input type=\"text\" class=\"textbox\" style=\"width:200px;\" name=\"n_s_WE_nazwa_ro_000\" size=\"20\" maxlength=\"20\" value=\"\"                      ><br>\x0D\x0A\
  <font class=\"css-font-style2\">Uszk </font><input type=\"text\" class=\"textbox\" style=\"width:200px;\" name=\"n_s_WE_nazwa_uszk_000\" size=\"20\" maxlength=\"20\" value=\"\"                      ><br>\x0D\x0A\
 <font class=\"css-font-style2\">Czas zwloki</font>\x0D\x0A\
  <input type=\"text\" class=\"textbox\" style=\"width:50px;\" name=\"n_s_WE_czas_reak_000\" size=\"5\" maxlength=\"5\" value=\"00:00\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\"><font class=\"css-font-style2\">m:s</font><br>\x0D\x0A\
  <font class=\"css-font-style2\">na czas </font>\x0D\x0A\
  <input type=\"text\" class=\"textbox\" style=\"width:50px;\" name=\"n_s_WE_czas_przyt_000\" size=\"5\" maxlength=\"5\" value=\"00:00\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\"><font class=\"css-font-style2\">m:s</font><br>\x0D\x0A\
</div></div>\x0D\x0A\
";
static const char HttpWyCyfr[]="\
<div class=\"corner-radius2\" style=\"margin-left: 0px\">\x0D\x0A\
<div class=\"corner-radius\" style=\"margin-left: 10px\">\x0D\x0A\
  <font class=\"css-font-style\"><b>Wyjscie Cyfrowe port 0  </b></font><br>\x0D\x0A\  
  <input type=\"text\" class=\"textbox\" style=\"width:270px;\" name=\"n_s_PK_nazwa_000\" size=\"30\" maxlength=\"30\" value=\"\"                               ><br>\x0D\x0A\
  <font class=\"css-font-style2\">ON &nbsp;&nbsp;</font><input type=\"text\" class=\"textbox\" style=\"width:200px;\" name=\"n_s_PK_nazwa_on_000\" size=\"20\" maxlength=\"20\" value=\"\"                      ><br>\x0D\x0A\
  <font class=\"css-font-style2\">OFF </font><input type=\"text\" class=\"textbox\" style=\"width:200px;\" name=\"n_s_PK_nazwa_of_000\" size=\"20\" maxlength=\"20\" value=\"\"                      ><br>\x0D\x0A\
  <br>\x0D\x0A\
  <br>\x0D\x0A\	
  <br>v_progrIRa                                                                                       \x0D\x0A\
  <br>v_progrIRb                                                                                       \x0D\x0A\
</div></div>\x0D\x0A\
";
static const char HttpLora[]="\
<div class=\"corner-radius2\" style=\"margin-left: 0px\">\x0D\x0A\
<div class=\"corner-radius\" style=\"margin-left: 10px\">\x0D\x0A\
 <font class=\"css-font-style\"><b>Uswienia sieci LoRa</b></font><br>\x0D\x0A\  
 <table><tr><td width=\"145px\"><font class=\"css-font-style2\">Frequency </font></td><td><div id=\"mainselection\"><select name=\"n_s_Lora_freq_000\" ><option value=\"0\" selected >434 MHz</option><option value=\"1\"          >435 MHz</option><option value=\"2\"          >436 MHz</option><option value=\"3\"          >440 MHz</option><option value=\"4\"          >470 MHz</option></select></div></td></tr></table>\x0D\x0A\  
 <table><tr><td><font class=\"css-font-style2\">Output Power</font></td><td><div id=\"mainselection\"><select name=\"n_s_Lora_power_000\" ><option value=\"0\" selected >50 mW</option><option value=\"1\"          >25 mW</option><option value=\"2\"          >12.6 mW</option><option value=\"3\"          >6.3 mW</option></select></div></td></tr></table>\x0D\x0A\  
 <table><tr><td><font class=\"css-font-style2\">Spread Factor </font></td><td><div id=\"mainselection\"><select name=\"n_s_Lora_spread_000\" ><option value=\"0\" selected >64 chips</option><option value=\"1\"          >128 chips</option><option value=\"2\"          >256 chips</option><option value=\"3\"          >512 chips</option><option value=\"4\"          >1024 chips</option><option value=\"5\"          >2048 chips</option><option value=\"6\"          >4096 chips</option></select></div></td></tr></table>\x0D\x0A\  
 <table><tr><td width=\"140px\"><font class=\"css-font-style2\">Bandwith </font></td><td><div id=\"mainselection\"><select name=\"n_s_Lora_bandwidth_000\" ><option value=\"0\" selected >7.8 KHz</option><option value=\"1\"          >10.4 KHz</option><option value=\"2\"          >15.6 KHz</option><option value=\"3\"          >20.8 KHz</option><option value=\"4\"          >31.2 KHz</option><option value=\"5\"          >41.7 KHz</option><option value=\"6\"          >62.5 KHz</option><option value=\"7\"          >125 KHz</option><option value=\"8\"          >250 KHz</option><option value=\"9\"          >500 KHz</option></select></div></td></tr></table>\x0D\x0A\  
 <table><tr><td><font class=\"css-font-style2\">Packet lenght</font></td><td><div id=\"mainselection\"><select name=\"n_s_Lora_packetlen_000\" ><option value=\"0\" selected >2 bytes</option><option value=\"1\"          >10 bytes</option><option value=\"2\"          >50 bytes</option><option value=\"3\"          >100 bytes</option><option value=\"4\"          >250 bytes</option></select></div></td></tr></table>\x0D\x0A\
</div></div>\x0D\x0A\
";

static const char HttpCzas[]="\
<form method=\"get\" action=\"lpc.cgi/A117\" data-ajax=\"false\">\x0D\x0A\
<div class=\"corner-radius2\" style=\"margin-left: 0px\">\x0D\x0A\
<div class=\"corner-radius\" style=\"margin-left: 10px\">\x0D\x0A\
<font class=\"css-font-style\">Ustawienie Czasu</font><br>\x0D\x0A\
<table><tr>\x0D\x0A\
<td width=\"65px\"></td>\x0D\x0A\
<td width=\"60px\"><font class=\"css-font-style2\">godz</font></td>\x0D\x0A\
<td width=\"75px\"><font class=\"css-font-style2\">min</font></td>\x0D\x0A\
<td><font class=\"css-font-style2\">sec</font></td>\x0D\x0A\
</tr></table>\x0D\x0A\ 
<table><tr>\x0D\x0A\
<td><font class=\"css-font-style2\" >Czas &nbsp;&nbsp;</font></td>\x0D\x0A\
<td><input type=\"text\" class=\"textbox\" style=\"width:25px;\" name=\"n_s_Czas_godz_000\" size=\"2\" maxlength=\"2\" value=\"00\"  onkeypress=\"return maskujKlawisze(event, '+-.0123456789');\"></td><td><font class=\"css-font-style2\">:</font></td>\x0D\x0A\
<td><input type=\"text\" class=\"textbox\" style=\"width:25px;\" name=\"n_s_Czas_min_000\" size=\"2\" maxlength=\"2\" value=\"00\"  onkeypress=\"return maskujKlawisze(event, '+-.0123456789');\"></td><td><font class=\"css-font-style2\">:</font></td>\x0D\x0A\
<td><input type=\"text\" class=\"textbox\" style=\"width:25px;\" name=\"n_s_Czas_sec_000\" size=\"2\" maxlength=\"2\" value=\"00\"  onkeypress=\"return maskujKlawisze(event, '+-.0123456789');\"></td>\x0D\x0A\
</tr></table>\x0D\x0A\
<table><tr>\x0D\x0A\
<td><font class=\"css-font-style2\" >Data &nbsp;&nbsp;</font></td>\x0D\x0A\
<td><input type=\"text\" class=\"textbox\" style=\"width:25px;\" name=\"n_s_Czas_rok_000\" size=\"2\" maxlength=\"2\" value=\"00\"  onkeypress=\"return maskujKlawisze(event, '+-.0123456789');\"></td><td><font class=\"css-font-style2\">/</font></td>\x0D\x0A\
<td><input type=\"text\" class=\"textbox\" style=\"width:25px;\" name=\"n_s_Czas_mies_000\" size=\"2\" maxlength=\"2\" value=\"00\"  onkeypress=\"return maskujKlawisze(event, '+-.0123456789');\"></td><td><font class=\"css-font-style2\">/</font></td>\x0D\x0A\
<td><input type=\"text\" class=\"textbox\" style=\"width:25px;\" name=\"n_s_Czas_dzien_000\" size=\"2\" maxlength=\"2\" value=\"00\"  onkeypress=\"return maskujKlawisze(event, '+-.0123456789');\"></td>\x0D\x0A\
</tr></table>\x0D\x0A\
<table><tr>\x0D\x0A\
<td width=\"65px\"></td>\x0D\x0A\ 
<td width=\"60px\"><font class=\"css-font-style2\">rok</font></td>\x0D\x0A\
<td width=\"75px\"><font class=\"css-font-style2\">mies</font></td>\x0D\x0A\
<td><font class=\"css-font-style2\">dzien</font></td>\x0D\x0A\
</tr></table>\x0D\x0A\
<font class=\"css-font-style2\">Dzien tygodnia</font><input type=\"text\" class=\"textbox\" style=\"width:25px;\" name=\"n_s_Czas_tyg_000\" size=\"2\" maxlength=\"2\" value=\"--\"  onkeypress=\"return maskujKlawisze(event, '');\">\x0D\x0A\
<br><br><button type=\"submit\" name=\"n_czas_zapisz\" class=\"css_button\">Zapisz</button>\x0D\x0A\
</div></div>\x0D\x0A\
</form>\x0D\x0A\
";

static const char HttpStrWWW[]="\
<div class=\"corner-radius2\" style=\"margin-left: 0px\">\x0D\x0A\
<div class=\"corner-radius\" style=\"margin-left: 10px\">\x0D\x0A\
<font class=\"css-font-style\">Ustawienia panelu WWW</font><br>\x0D\x0A\
  <font class=\"css-font-style2\">Login</font>\x0D\x0A\
  <input type=\"text\" class=\"textbox\" style=\"width:240px;\" name=\"n_s_log_000\" size=\"30\" maxlength=\"30\" value=\"\"                               ><br>\x0D\x0A\
  <font class=\"css-font-style2\">Haslo</font>\x0D\x0A\
  <input type=\"text\" class=\"textbox\" style=\"width:240px;\" name=\"n_s_has_000\" size=\"30\" maxlength=\"30\" value=\"\"                               ><br><br>\x0D\x0A\
  <font class=\"css-font-style2\">Odswiezanie</font><input type=\"text\" class=\"textbox\" style=\"width:50px;\" name=\"n_s_Poz_refr_000\" size=\"5\" maxlength=\"5\" value=\"00:00\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\"><font class=\"css-font-style2\">m:s</font><br>\x0D\x0A\
 </div></div>\x0D\x0A\
";

static const char HttpEkr[]="\
<div class=\"corner-radius2\" style=\"margin-left: 0px\">\x0D\x0A\
<div class=\"corner-radius\" style=\"margin-left: 10px\">\x0D\x0A\
<font class=\"css-font-style\">Ustawienia ekranu LCD</font><br>\x0D\x0A\
<br><a href=\"/lcd\" class=\"shiny-button\"><strong>Ekran LCD</strong></a>\x0D\x0A\
</div></div>\x0D\x0A\
";
/*
<div class=\"corner-radius2\" style=\"margin-left: 0px\">\x0D\x0A\
<div class=\"corner-radius\" style=\"margin-left: 10px\">\x0D\x0A\
<br><a href=\"lpc.cgi/n_110_zapisz\" class=\"shiny-button\"><strong>Restart</strong></a>\x0D\x0A\
</div></div>\x0D\x0A\*/



/*
static const char HttpRejestr[]="\
<div class=\"corner-radius2\" style=\"margin-left: 0px\">\x0D\x0A\
<div class=\"corner-radius\" style=\"margin-left: 10px\">\x0D\x0A\
 <font class=\"css-font-style\" style=\"font-family: Courier\"><b>Rejestrator Pomiarow</b></font><br>\x0D\x0A\
 <font class=\"css-font-style2\">Funkcja Rejestratora:</font><br><div id=\"mainselection\"><select name=\"n_s_Rej_akt_000\" ><option value=\"nie\" selected >NIEAKTYWNA</option><option value=\"tak\"          >AKTYWNA</option></select></div>\x0D\x0A\
 <font class=\"css-font-style2\">Zapis co </font><input type=\"text\" class=\"textbox\" style=\"width:50px;\" name=\"n_s_Rej_intr_000\" size=\"5\" maxlength=\"5\" value=\"00:00\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\"><font class=\"css-font-style2\">m:s</font><br>\x0D\x0A\
 ##** <font class=\"css-font-style2\">Zapis pomiarow:</font><br><div id=\"mainselection\"><select name=\"n_s_Rej_wstrz_000\" ><option value=\"nie\" selected >KONTYNUOWANY</option><option value=\"tak\"          >WSTRZYMANY</option></select></div><br>\x0D\x0A\
 <br><a href=\"/pomiar\" class=\"shiny-button\"><strong>Dane Pomiarowe</strong></a>**@\x0D\x0A\
 </div></div>\x0D\x0A\
  <div class=\"corner-radius2\" style=\"margin-left: 0px; width: 380px;\">\x0D\x0A\
 <div class=\"corner-radius\" style=\"margin-left: 10px; width: 350px;\">\x0D\x0A\
 <font class=\"css-font-style\" style=\"font-family: Courier\"><b>Rejestrator Zdarzen</b></font><br>\x0D\x0A\
 <a href=\"TempWilg.txt\" class=\"shiny-button\">Temperatura Wilgotnosc</a><br>\x0D\x0A\
 <a href=\"TempWilg.txt\" class=\"shiny-button\"> Czujniki zwar-rozwar</a><br>\x0D\x0A\
 <a href=\"TempWilg.txt\" class=\"shiny-button\"> Przekazniki Sterowanie OC</a><br>\x0D\x0A\
 <a href=\"TempWilg.txt\" class=\"shiny-button\"> Rejestr Zbiorczy</a><br><br>\x0D\x0A\
 <a href=\"/KRZ\" class=\"shiny-button\" style=\"background-color: #5555ff;\"> Kasuj Rejestr Zdarzen</a><br>\x0D\x0A\
 </div></div>\x0D\x0A\
  <div class=\"corner-radius2\" style=\"margin-left: 0px; width: 380px;\">\x0D\x0A\
 <div class=\"corner-radius\" style=\"margin-left: 10px; width: 350px;\">\x0D\x0A\
 <font class=\"css-font-style\" style=\"font-family: Courier\"><b>Raportowanie <br> Pomiarów i Zdarzen</b></font><br>\x0D\x0A\
 <font class=\"css-font-style2\" style=\"font-family: Courier\"><b>Wysylanie e-mail`i</b></font><br>\x0D\x0A\
 <div id=\"mainselection\"><select name=\"n_s_RRapZawSel_000\" ><option value=\"0\" selected >ZE ZDARZENIAMI</option><option value=\"1\"          >Z POMIARAMI</option><option value=\"2\"          >FUNKCJA NIEAKTYWNA</option></select></div>\x0D\x0A\
 <font class=\"css-font-style2\" style=\"font-family: Courier\"><b>przez siec</b></font><div id=\"mainselection\"><select name=\"n_s_RRapSiecSel_000\" ><option value=\"0\" selected >LAN</option><option value=\"1\"          >WiFi</option><option value=\"2\"          >GSM</option></select></div>\x0D\x0A\
 <font class=\"css-font-style2\" style=\"font-family: Courier\"><b>w interwale czasowym</b></font><div id=\"mainselection\"><select name=\"n_s_RRapTimSel_000\" ><option value=\"0\" selected >CODZIENNIE</option><option value=\"1\"          >Po</option><option value=\"2\"          >Wt</option><option value=\"3\"          >Sr</option><option value=\"4\"          >Cz</option><option value=\"5\"          >Pi</option><option value=\"6\"          >So</option><option value=\"7\"          >Ni</option></select></div><font class=\"css-font-style2\" style=\"font-family: Courier\"><b>o godzinie </b></font><input type=\"text\" class=\"textbox\" style=\"width:50px;\" name=\"n_s_RRapTimGodz_000\" size=\"5\" maxlength=\"5\" value=\"00:00\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\">\x0D\x0A\
 </div></div>\x0D\x0A\
";*/
static const char HttpRejestr[]="\
<div class=\"corner-radius2\" style=\"margin-left: 0px\">\x0D\x0A\
<div class=\"corner-radius\" style=\"margin-left: 10px\">\x0D\x0A\
 <font class=\"css-font-style\" style=\"font-family: Courier\"><b>Rejestrator Pomiarow</b></font><br>\x0D\x0A\
 <font class=\"css-font-style2\">Funkcja Rejestratora:</font><br><div id=\"mainselection\"><select name=\"n_s_Rej_akt_000\" ><option value=\"nie\" selected >NIEAKTYWNA</option><option value=\"tak\"          >AKTYWNA</option></select></div>\x0D\x0A\
 <font class=\"css-font-style2\">Zapis co </font><input type=\"text\" class=\"textbox\" style=\"width:50px;\" name=\"n_s_Rej_intr_000\" size=\"5\" maxlength=\"5\" value=\"00:00\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\"><font class=\"css-font-style2\">m:s</font><br>\x0D\x0A\
 ##** <font class=\"css-font-style2\">Zapis pomiarow:</font><br><div id=\"mainselection\"><select name=\"n_s_Rej_wstrz_000\" ><option value=\"nie\" selected >KONTYNUOWANY</option><option value=\"tak\"          >WSTRZYMANY</option></select></div><br>\x0D\x0A\
 <br><a href=\"/pomiar\" class=\"shiny-button\"><strong>Dane Pomiarowe</strong></a>**@\x0D\x0A\
 </div></div>\x0D\x0A\
  <div class=\"corner-radius2\" style=\"margin-left: 0px; width: 380px;\">\x0D\x0A\
 <div class=\"corner-radius\" style=\"margin-left: 10px; width: 350px;\">\x0D\x0A\
 <font class=\"css-font-style\" style=\"font-family: Courier\"><b>Rejestrator Zdarzen</b></font><br>\x0D\x0A\
 <a href=\"TempWilg.txt\" class=\"shiny-button\"> Rejestr Zbiorczy</a><br><br>\x0D\x0A\
 <a href=\"/KRZ\" class=\"shiny-button\" style=\"background-color: #5555ff;\"> Kasuj Rejestr Zdarzen</a><br>\x0D\x0A\
 </div></div>\x0D\x0A\
  <div class=\"corner-radius2\" style=\"margin-left: 0px; width: 380px;\">\x0D\x0A\
 <div class=\"corner-radius\" style=\"margin-left: 10px; width: 350px;\">\x0D\x0A\
 <font class=\"css-font-style\" style=\"font-family: Courier\"><b>Raportowanie <br> Pomiarów i Zdarzen</b></font><br>\x0D\x0A\
 <font class=\"css-font-style2\" style=\"font-family: Courier\"><b>Wysylanie e-mail`i</b></font><br>\x0D\x0A\
 <div id=\"mainselection\"><select name=\"n_s_RRapZawSel_000\" ><option value=\"0\" selected >ZE ZDARZENIAMI</option><option value=\"1\"          >Z POMIARAMI</option><option value=\"2\"          >FUNKCJA NIEAKTYWNA</option></select></div>\x0D\x0A\
 <font class=\"css-font-style2\" style=\"font-family: Courier\"><b>przez siec</b></font><div id=\"mainselection\"><select name=\"n_s_RRapSiecSel_000\" ><option value=\"0\" selected >LAN</option><option value=\"1\"          >WiFi</option><option value=\"2\"          >GSM</option></select></div>\x0D\x0A\
 <font class=\"css-font-style2\" style=\"font-family: Courier\"><b>w interwale czasowym</b></font><div id=\"mainselection\"><select name=\"n_s_RRapTimSel_000\" ><option value=\"0\" selected >CODZIENNIE</option><option value=\"1\"          >Po</option><option value=\"2\"          >Wt</option><option value=\"3\"          >Sr</option><option value=\"4\"          >Cz</option><option value=\"5\"          >Pi</option><option value=\"6\"          >So</option><option value=\"7\"          >Ni</option></select></div><font class=\"css-font-style2\" style=\"font-family: Courier\"><b>o godzinie </b></font><input type=\"text\" class=\"textbox\" style=\"width:50px;\" name=\"n_s_RRapTimGodz_000\" size=\"5\" maxlength=\"5\" value=\"00:00\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\">\x0D\x0A\
 </div></div>\x0D\x0A\
";




static const char HttpTermost[]="\
<div class=\"corner-radius2\" style=\"margin-left: 0px\">\x0D\x0A\
<div class=\"corner-radius\" style=\"margin-left: 10px\">\x0D\x0A\
  <font class=\"css-font-style\" style=\"font-family: Courier\"><b>Termo(Higro)stat</b></font><br>\x0D\x0A\
  <table><tr><td><font class=\"css-font-style2\">Dla czujki:</font></td><td><div id=\"mainselection\"><select name=\"n_s_Term_seltempwilg_000\" >\x0D\x0A\   
v_seltempwilg                                          \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
 </select></div></td></tr></table>\x0D\x0A\
  <font class=\"css-font-style2\">Dla portu nr </font><font size=\"5\" color=\"#eeeeee\" id=\"n_s_Term_nr_wy_000\">00</font><br><br>\x0D\x0A\
  <font class=\"css-font-style2\">Prog &nbsp;on-off</font><input type=\"text\" class=\"textbox\" style=\"width:50px;\" name=\"n_s_Term_prog_000\" size=\"5\" maxlength=\"5\" value=\"+00.0\"  onkeypress=\"return maskujKlawisze(event, '+-.0123456789');\"><font class=\"css-font-style2\">°C (x@)</font><br>\x0D\x0A\
  <font class=\"css-font-style2\">Histereza</font><input type=\"text\" class=\"textbox\" style=\"width:50px;\" name=\"n_s_Term_hist_000\" size=\"5\" maxlength=\"5\" value=\"+00.0\" onkeypress=\"return maskujKlawisze(event, '+-.0123456789');\"><font class=\"css-font-style2\">°C (x@)</font><br>\x0D\x0A\
  <font class=\"css-font-style2\">Czas zwloki</font><input type=\"text\" class=\"textbox\" style=\"width:50px;\" name=\"n_s_Term_czas_reak_000\" size=\"5\" maxlength=\"5\" value=\"00:00\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\"><font class=\"css-font-style2\">m:s</font><br>\x0D\x0A\
</div></div>\x0D\x0A\
";

static const char HttpTimer[]="\
<div class=\"corner-radius2\" style=\"margin-left: 0px; width: 415px;\">\x0D\x0A\
<div class=\"corner-radius\" style=\"margin-left: 10px; width: 385px;\">\x0D\x0A\
  <font class=\"css-font-style\" style=\"font-family: Courier\"><b>Timer Wyjscie </b></font><br>\x0D\x0A\
    <font class=\"css-font-style2\">Godziny zalaczenia</font><font size=\"2\" color=\"white\">[godz:min:sec]</font><br>\x0D\x0A\
	<input type=\"text\" class=\"textbox\" style=\"width:75px;\" name=\"n_s_Tim_godzON1_000\" size=\"8\" maxlength=\"8\" value=\"00:00:00\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\">\x0D\x0A\
	<input type=\"text\" class=\"textbox\" style=\"width:75px;\" name=\"n_s_Tim_godzON2_000\" size=\"8\" maxlength=\"8\" value=\"00:00:00\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\">\x0D\x0A\
	<input type=\"text\" class=\"textbox\" style=\"width:75px;\" name=\"n_s_Tim_godzON3_000\" size=\"8\" maxlength=\"8\" value=\"00:00:00\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\">\x0D\x0A\
	<input type=\"text\" class=\"textbox\" style=\"width:75px;\" name=\"n_s_Tim_godzON4_000\" size=\"8\" maxlength=\"8\" value=\"00:00:00\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\"> \x0D\x0A\ 
	<font class=\"css-font-style2\">Godziny wylaczenia</font><font size=\"2\" color=\"white\">[godz:min:sec]</font><br>\x0D\x0A\
	<input type=\"text\" class=\"textbox\" style=\"width:75px;\" name=\"n_s_Tim_godzOF1_000\" size=\"8\" maxlength=\"8\" value=\"00:00:00\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\">\x0D\x0A\
	<input type=\"text\" class=\"textbox\" style=\"width:75px;\" name=\"n_s_Tim_godzOF2_000\" size=\"8\" maxlength=\"8\" value=\"00:00:00\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\">\x0D\x0A\
	<input type=\"text\" class=\"textbox\" style=\"width:75px;\" name=\"n_s_Tim_godzOF3_000\" size=\"8\" maxlength=\"8\" value=\"00:00:00\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\">\x0D\x0A\
	<input type=\"text\" class=\"textbox\" style=\"width:75px;\" name=\"n_s_Tim_godzOF4_000\" size=\"8\" maxlength=\"8\" value=\"00:00:00\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\">\x0D\x0A\
    <font class=\"css-font-style2\">Dni tygodnia:</font><br>\x0D\x0A\
	<table><tr><td width=\"89px\"></td><td><font size=\"3\" color=\"#9edf0f\" ><b>Po</b></font><td width=\"2px\"></td><td><font size=\"3\" color=\"#9edf0f\" ><b>Wt</b></font><td width=\"4px\"></td><td><font size=\"3\" color=\"#9edf0f\" ><b>Sr</b></font><td width=\"4px\"></td><td><font size=\"3\" color=\"#9edf0f\" ><b>Cz</b></font><td width=\"5px\"></td><td><font size=\"3\" color=\"#9edf0f\" ><b>Pi</b></font><td width=\"4px\"></td><td><font size=\"3\" color=\"#9edf0f\" ><b>So</b></font><td width=\"5px\"></td><td><font size=\"3\" color=\"#9edf0f\" ><b>Ni</b></font><td width=\"3px\"></td></tr></table>\x0D\x0A\
	<input type=\"checkbox\" id=\"n_s_checkbox1_000\" name=\"n_s_Tim_akt1_000\" class=\"regular-checkbox checkbox\"          /><label for=\"n_s_checkbox1_000\"></label>\x0D\x0A\
    <input type=\"checkbox\" id=\"n_s_checkbox2_000\" name=\"n_s_Tim_akt2_000\" class=\"regular-checkbox checkbox\"          /><label for=\"n_s_checkbox2_000\"></label>\x0D\x0A\
	<input type=\"checkbox\" id=\"n_s_checkbox3_000\" name=\"n_s_Tim_akt3_000\" class=\"regular-checkbox checkbox\"          /><label for=\"n_s_checkbox3_000\"></label>\x0D\x0A\
	<input type=\"checkbox\" id=\"n_s_checkbox4_000\" name=\"n_s_Tim_akt4_000\" class=\"regular-checkbox checkbox\"          /><label for=\"n_s_checkbox4_000\"></label>\x0D\x0A\
	<input type=\"checkbox\" id=\"n_s_checkbox5_000\" name=\"n_s_Tim_akt5_000\" class=\"regular-checkbox checkbox\"          /><label for=\"n_s_checkbox5_000\"></label>\x0D\x0A\
	<input type=\"checkbox\" id=\"n_s_checkbox6_000\" name=\"n_s_Tim_akt6_000\" class=\"regular-checkbox checkbox\"          /><label for=\"n_s_checkbox6_000\"></label>\x0D\x0A\
	<input type=\"checkbox\" id=\"n_s_checkbox7_000\" name=\"n_s_Tim_akt7_000\" class=\"regular-checkbox checkbox\"          /><label for=\"n_s_checkbox7_000\"></label>\x0D\x0A\
	<table><tr><td width=\"95px\"></td><td><font class=\"css-font-style2\">Aktywacja</font></td><td><div id=\"mainselection\"><select name=\"n_s_Tim_akt8_000\" ><option value=\"nie\" selected >NIE</option><option value=\"tak\"          >TAK</option></select></div></td></tr></table>\x0D\x0A\
</div></div>\x0D\x0A\
";

static const char HttpUstawIP[]="\
\x0D\x0A\
<div class=\"corner-radius2\" style=\"margin-left: 0px\">\x0D\x0A\
<div class=\"corner-radius\" style=\"margin-left: 10px\">\x0D\x0A\
\x0D\x0A\
  <font class=\"css-font-style\">Ustawienia sieci Wifi</font><br>\x0D\x0A\
  <font class=\"css-font-style2\" >MAC &nbsp;&nbsp;</font><input type=\"text\" class=\"textbox\" style=\"width:150px;\" name=\"n_s_Lan_mac_000\" size=\"20\" maxlength=\"12\" value=\"\"             onkeypress=\"return maskujKlawisze(event, '0123456789aAbBcCdDeEfF');\"><br>\x0D\x0A\
  <font class=\"css-font-style2\" >IP &nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;</font><input type=\"text\" class=\"textbox\" style=\"width:150px;\" name=\"n_s_Lan_ip_000\" id=\"n_s_Lan_ip_001\" size=\"20\"    maxlength=\"15\" value=\"\"                lan_disabled onkeypress=\"return maskujKlawisze(event, '0123456789.');\"><br>\x0D\x0A\
  <font class=\"css-font-style2\" >Maska </font><input type=\"text\" class=\"textbox\" style=\"width:150px;\" name=\"n_s_Lan_mask_000\" id=\"n_s_Lan_mask_001\" size=\"20\" maxlength=\"15\" value=\"\"                lan_disabled onkeypress=\"return maskujKlawisze(event, '0123456789.');\"><br>\x0D\x0A\
  <font class=\"css-font-style2\" >Brama </font><input type=\"text\" class=\"textbox\" style=\"width:150px;\" name=\"n_s_Lan_br_000\" id=\"n_s_Lan_br_001\" size=\"20\" maxlength=\"15\" value=\"\"                lan_disabled onkeypress=\"return maskujKlawisze(event, '0123456789.');\"><br>\x0D\x0A\
  <font class=\"css-font-style2\" >Port &nbsp;</font><input type=\"text\" class=\"textbox\" style=\"width:50px;\" name=\"n_s_Lan_port_000\" size=\"5\" maxlength=\"5\" value=\"\"      onkeypress=\"return maskujKlawisze(event, '0123456789.');\"><br>\x0D\x0A\
  ##**<table><tr><td><font class=\"css-font-style2\">&nbsp;&nbsp;&nbsp;&nbsp;DHCP</font></td><td><div id=\"mainselection\"><select name=\"n_s_Lan_param_000\"  id=\"n_s_Lan_param_001\" onmousedown=\"enableChart();\"><option value=\"nie\" selected >NIE</option><option value=\"tak\"          >TAK</option></select></div></td></tr></table>**@\x0D\x0A\	
</div></div>\x0D\x0A\
";

static const char HttpUstawWifiAP[]="\
<div class=\"corner-radius2\" style=\"margin-left: 0px\">\x0D\x0A\
<div class=\"corner-radius\" style=\"margin-left: 10px\">\x0D\x0A\
  <font class=\"css-font-style\">Ustawienia sieci Wifi</font><br> \x0D\x0A\
  <font class=\"css-font-style2\" >SSID &nbsp;</font><input type=\"text\" class=\"textbox\" style=\"width:270px;\" name=\"n_s_Wifi_ssid_000\" size=\"30\" maxlength=\"40\" value=\"\"                                            ><br>\x0D\x0A\
  <font class=\"css-font-style2\" >Haslo &nbsp;</font><input type=\"text\" class=\"textbox\" style=\"width:270px;\" name=\"n_s_Wifi_haslo_000\" size=\"30\" maxlength=\"40\" value=\"\"                                           ><br>\x0D\x0A\
  <font class=\"css-font-style2\">&nbsp;&nbsp;&nbsp;&nbsp;Aktywacja polaczenia</font>\x0D\x0A\
  <div id=\"mainselection\"><select name=\"n_s_Wifi_par1_000\"><option value=\"nie\"          >NIE</option><option value=\"tak\" selected >TAK</option></select></div>\x0D\x0A\
</div></div>\x0D\x0A\
";

static const char HttpUstawEmailNad[]="\
<div class=\"corner-radius2\" style=\"margin-left: 0px; height: 660px;\">\x0D\x0A\
<div class=\"corner-radius\" style=\"margin-left: 10px; height: 630px;\">\x0D\x0A\
  <font class=\"css-font-style\">Skrzynka Nadawcza</font><br>\x0D\x0A\
  <font class=\"css-font-style2\" ><b>Tryb &nbsp;&nbsp; </b></font><font class=\"css-font-style2\" ><b>IP sewera poczty &nbsp;</b></font><table><tr><td><div id=\"mainselection\"><select name=\"n_s_email_tryb_000\"><option value=\"0\"           >LAN</option><option value=\"1\"           >WiFi</option></select></div></td><td></td><td></td><td></td><td></td><td><input type=\"text\" class=\"textbox\" style=\"width:170px;\" name=\"n_s_email_ip_000\" size=\"17\" maxlength=\"17\" value=\"\"                                           ></td></tr></table>\x0D\x0A\
  <font class=\"css-font-style2\" ><b>Skrzynka nadawcza &nbsp;</b></font><input type=\"text\" class=\"textbox\" style=\"width:270px;\" name=\"n_s_email_nad_000\" size=\"30\" maxlength=\"40\" value=\"\"                                           >\x0D\x0A\
  <font class=\"css-font-style2\" ><b>Haslo &nbsp;</b></font><input type=\"text\" class=\"textbox\" style=\"width:270px;\" name=\"n_s_email_has_000\" size=\"30\" maxlength=\"40\" value=\"\"                                           >\x0D\x0A\
  <font class=\"css-font-style2\" ><b>Port &nbsp;</b></font><input type=\"text\" class=\"textbox\" style=\"width:70px;\" name=\"n_s_email_port_000\" size=\"5\" maxlength=\"5\" value=\"\"                                           >\x0D\x0A\
<br><br>\x0D\x0A\
&nbsp;<button type=\"submit\" name=\"n_109_zapisz\" class=\"css_button\">Zapisz</button>\x0D\x0A\
 </form></div></div>\x0D\x0A\
 <div class=\"corner-radius2\" style=\"margin-left: 0px; height: 660px;\">\x0D\x0A\
 <div class=\"corner-radius\" style=\"margin-left: 10px; height: 630px;\">\x0D\x0A\
  <br><a href=\"lpc.cgi/testemail\" class=\"shiny-button\">Wyslij &nbsp;Email &nbsp;Testowy</a><br>\x0D\x0A\
 <font size=\"4\" color=\"white\">v_info_email_ENC                                                                                    </font>\x0D\x0A\
 <br><br><a href=\"sesjaSMTP.txt\" class=\"shiny-button\">Podglad &nbsp;Sesji &nbsp;SMTP</a><br>\x0D\x0A\
 </div></div>\x0D\x0A\
";
/*static const char HttpUstawPunktAP[]="\
\x0D\x0A\
<div class=\"corner-radius2\" style=\"margin-left: 0px\">\x0D\x0A\
<div class=\"corner-radius\" style=\"margin-left: 10px\">\x0D\x0A\
  <font class=\"css-font-style\">Ustawienie Punktu AP</font><br> \x0D\x0A\
  <font class=\"css-font-style2\" >SSID &nbsp;</font><input type=\"text\" class=\"textbox\" style=\"width:270px;\" name=\"n_s_Wifi_AP_ssid_000\" size=\"30\" maxlength=\"40\" value=\"\"                                            ><br>\x0D\x0A\
  <font class=\"css-font-style2\" >Haslo &nbsp;</font><input type=\"text\" class=\"textbox\" style=\"width:270px;\" name=\"n_s_Wifi_AP_haslo_000\" size=\"30\" maxlength=\"40\" value=\"\"                                           ><br>\x0D\x0A\
 <font class=\"css-font-style2\">&nbsp;&nbsp;&nbsp;&nbsp;Aktywacja polaczenia</font>\x0D\x0A\
  <div id=\"mainselection\"><select name=\"n_s_Wifi_par2_000\"><option value=\"nie\"          >NIE</option><option value=\"tak\" selected >TAK</option></select></div>\x0D\x0A\
 <br><button type=\"submit\" name=\"n_109_zapisz\" class=\"css_button\">Zapisz</button>\x0D\x0A\
</div></div>\x0D\x0A\
";*/

static const char HttpUstawGSM[]="\
<div class=\"corner-radius2\" style=\"margin-left: 0px\">\x0D\x0A\
<div class=\"corner-radius\" style=\"margin-left: 10px\">\x0D\x0A\
  <font class=\"css-font-style\">Status modemu GSM</font><br> \x0D\x0A\
  <font class=\"css-font-style2\" >Stan &nbsp;</font>\x0D\x0A\
  <font class=\"css_list\">  </font><input type=\"text\" class=\"textbox\" style=\"width:240px;\" name=\"n_s_M590Einfo_000\" size=\"17\" maxlength=\"17\" value=\"                              \" readonly><br>\x0D\x0A\
  <font class=\"css-font-style2\">Zasieg GSM</font> \x0D\x0A\
  <font class=\"css_list\">  </font><input type=\"text\" class=\"textbox\" style=\"width:25px;\" name=\"n_s_M590Ezasieg_000\" value=\"  \" readonly><br><br>\x0D\x0A\
  <font class=\"css-font-style\">Numer karty SIM</font><br> \x0D\x0A\
  <font class=\"css_list\">  </font><input type=\"text\" class=\"textbox\" style=\"width:240px;\" name=\"n_s_nrtel0_000\" size=\"17\" maxlength=\"17\" value=\"\"                               ><br>\x0D\x0A\
 <br><a href=\"/sesjaLogGSM.txt\" class=\"shiny-button\"><strong>Sesja Logowania GSM</strong></a>\x0D\x0A\
</div></div>\x0D\x0A\
\x0D\x0A\	
<div class=\"corner-radius2\" style=\"margin-left: 0px\">\x0D\x0A\
<div class=\"corner-radius\" style=\"margin-left: 10px\">\x0D\x0A\
  <font class=\"css-font-style\">Ustawienia GPRS</font><br> \x0D\x0A\
  <font class=\"css-font-style2\" >APN &nbsp;</font>\x0D\x0A\
  <font class=\"css_list\">  </font><input type=\"text\" class=\"textbox\" style=\"width:240px;\" name=\"n_s_GPRSapn_000\" size=\"17\" maxlength=\"30\" value=\"                              \"><br>\x0D\x0A\
  <font class=\"css-font-style2\" >Nazwa uzytkownika &nbsp;</font>\x0D\x0A\
  <font class=\"css_list\">  </font><input type=\"text\" class=\"textbox\" style=\"width:240px;\" name=\"n_s_GPRSusr_000\" size=\"17\" maxlength=\"30\" value=\"                              \"><br>\x0D\x0A\
  <font class=\"css-font-style2\" >Haslo &nbsp;</font>\x0D\x0A\
  <font class=\"css_list\">  </font><input type=\"text\" class=\"textbox\" style=\"width:240px;\" name=\"n_s_GPRShas_000\" size=\"17\" maxlength=\"30\" value=\"                              \"><br>\x0D\x0A\
</div></div>\x0D\x0A";
/*
static const char HttpMaskiSmsEmail[]="\
 <div class=\"corner-radius2\" style=\"margin-left: 0px width: 430px; height: 610px;\">\x0D\x0A\
 <div class=\"corner-radius\" style=\"margin-left: 5px width: 400px; height: 580px;\">\x0D\x0A\
 <table><tr><td><font class=\"css-font-style\">&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;v_telmail Uzytkownikow</font></td></tr></table>\x0D\x0A\
 <table><tr><td><font size=\"4\" color=\"#ccc\" style=\"padding: 20px;\">Te - &nbsp;&nbsp;temperatura, wilgotnosc</font></td></tr></table>\x0D\x0A\
 <table><tr><td><font size=\"4\" color=\"#ccc\" style=\"padding: 20px;\">We - &nbsp;&nbsp;wejscie cyfrowe</font></td></tr></table>\x0D\x0A\
 <table><tr><td><font class=\"css_list\">1.</font><input type=\"text\" class=\"textbox\" style=\"width:240px;\" name=\"n_s_nrtel1_000\" size=\"17\" maxlength=\"17\" value=\"\"                               ></td></tr>\x0D\x0A\
 <tr><td><font class=\"css_list\">2.</font><input type=\"text\" class=\"textbox\" style=\"width:240px;\" name=\"n_s_nrtel2_000\" size=\"17\" maxlength=\"17\" value=\"\"                               ></td></tr>\x0D\x0A\
 <tr><td><font class=\"css_list\">3.</font><input type=\"text\" class=\"textbox\" style=\"width:240px;\" name=\"n_s_nrtel3_000\" size=\"17\" maxlength=\"17\" value=\"\"                               ></td></tr>\x0D\x0A\
 <tr><td><font class=\"css_list\">4.</font><input type=\"text\" class=\"textbox\" style=\"width:240px;\" name=\"n_s_nrtel4_000\" size=\"17\" maxlength=\"17\" value=\"\"                               ></td></tr>\x0D\x0A\
 <tr><td><font class=\"css_list\">5.</font><input type=\"text\" class=\"textbox\" style=\"width:240px;\" name=\"n_s_nrtel5_000\" size=\"17\" maxlength=\"17\" value=\"\"                               ></td></tr>\x0D\x0A\
 <tr><td><font class=\"css_list\">6.</font><input type=\"text\" class=\"textbox\" style=\"width:240px;\" name=\"n_s_nrtel6_000\" size=\"17\" maxlength=\"17\" value=\"\"                               ></td></tr>\x0D\x0A\
 <tr><td><font class=\"css_list\">7.</font><input type=\"text\" class=\"textbox\" style=\"width:240px;\" name=\"n_s_nrtel7_000\" size=\"17\" maxlength=\"17\" value=\"\"                               ></td></tr>\x0D\x0A\
 <tr><td><font class=\"css_list\">8.</font><input type=\"text\" class=\"textbox\" style=\"width:240px;\" name=\"n_s_nrtel8_000\" size=\"17\" maxlength=\"17\" value=\"\"                               ></td></tr></table>\x0D\x0A\
 </div></div>\x0D\x0A\
<div class=\"corner-radius2\" style=\"margin-left: 0px; width: 430px; height: 610px;\" >\x0D\x0A\
<div class=\"corner-radius\"  style=\"margin-left: 5px; width: 400px; height: 580px;\" >\x0D\x0A\
<table><tr><td><font class=\"css-font-style\">&nbsp;&nbsp;&nbsp;&nbsp;Wybor portow dla powiadamiania v_powSM</font></td></tr></table>\x0D\x0A\
<table><tr><td><font class=\"css-font-style2\" style=\"padding: 0px;\"><b>Port:</b></font></td>\x0D\x0A\
 <td width=\"80px\"><font class=\"css-font-style2\"><b>1</b></font></td>\x0D\x0A\
 <td width=\"80px\"><font class=\"css-font-style2\"><b>2</b></font></td>\x0D\x0A\
 <td width=\"80px\"><font class=\"css-font-style2\"><b>3</b></font></td>\x0D\x0A\
 <td width=\"80px\"><font class=\"css-font-style2\"><b>4</b></font></td>\x0D\x0A\
 <td width=\"80px\"><font class=\"css-font-style2\"><b>5</b></font></td>\x0D\x0A\
 <td width=\"80px\"><font class=\"css-font-style2\"><b>6</b></font></td>\x0D\x0A\
 <td width=\"80px\"><font class=\"css-font-style2\"><b>7</b></font></td>\x0D\x0A\
</tr></table>\x0D\x0A\
";
*/
static const char HttpKomendyGSM[]="\			
  ";
/*static const char HttpKomendyGSM[]="\
<div class=\"corner-radius2\" style=\"margin-left: 0px\">\x0D\x0A\
<div class=\"corner-radius\" style=\"margin-left: 10px\">\x0D\x0A\
  <font class=\"css-font-style\">Lista komend SMS</font><br> \x0D\x0A\
  <table><tr><td><td width=\"20px\"></td><td width=\"40px\"><font class=\"css_list\">Te1</font></td><td width=\"20px\"></td><td><font size=\"4\" color=\"white\">Termostat nr 1</font></td></tr></table>\x0D\x0A\
  <table><tr><td><td width=\"20px\"></td><td width=\"40px\"><font class=\"css_list\">Ti1</font></td><td width=\"20px\"></td><td><font size=\"4\" color=\"white\">Timer nr 1</font></td></tr></table>\x0D\x0A\
  <table><tr><td><td width=\"20px\"></td><td width=\"40px\"><font class=\"css_list\">We1</font></td><td width=\"20px\"></td><td><font size=\"4\" color=\"white\">Wejscie nr 1</font></td></tr></table>\x0D\x0A\
  <table><tr><td><td width=\"20px\"></td><td width=\"40px\"><font class=\"css_list\">T1</font></td><td width=\"20px\"></td><td><font size=\"4\" color=\"white\">Czujka temp nr 1</font></td></tr></table>\x0D\x0A\
  <table><tr><td><td width=\"20px\"></td><td width=\"40px\"><font class=\"css_list\">STA</font></td><td width=\"20px\"></td><td><font size=\"4\" color=\"white\">Siec Wifi</font></td></tr></table>\x0D\x0A\
  <table><tr><td><td width=\"20px\"></td><td width=\"40px\"><font class=\"css_list\">AP</font></td><td width=\"20px\"></td><td><font size=\"4\" color=\"white\">Siec AP</font></td></tr></table>\x0D\x0A\
  <table><tr><td><td width=\"20px\"></td><td width=\"40px\"><font class=\"css_list\">LAN</font></td><td width=\"20px\"></td><td><font size=\"4\" color=\"white\">Siec LAN</font></td></tr></table>\x0D\x0A\
</div></div>\x0D\x0A\
<div class=\"corner-radius2\" style=\"margin-left: 0px\">\x0D\x0A\
<div class=\"corner-radius\" style=\"margin-left: 10px\">\x0D\x0A\
  <font class=\"css-font-style\">Lista komend SMS cd..</font><br> \x0D\x0A\
<table><tr><td><td width=\"20px\"></td><td width=\"40px\"><font class=\"css_list\">Rt</font></td><td width=\"20px\"></td><td><font size=\"4\" color=\"white\">Odczyt temp</font></td></tr></table>\x0D\x0A\
<table><tr><td><td width=\"20px\"></td><td width=\"40px\"><font class=\"css_list\">Rwy</font></td><td width=\"20px\"></td><td><font size=\"4\" color=\"white\">Stan wyjsc</font></td></tr></table>\x0D\x0A\
<table><tr><td><td width=\"20px\"></td><td width=\"40px\"><font class=\"css_list\">Rwe</font></td><td width=\"20px\"></td><td><font size=\"4\" color=\"white\">Stan wejsc</font></td></tr></table>\x0D\x0A\
<table><tr><td><td width=\"20px\"></td><td width=\"40px\"><font class=\"css_list\">Z1</font></td><td width=\"20px\"></td><td><font size=\"4\" color=\"white\">Zalacz wyjscie 1</font></td></tr></table>\x0D\x0A\
<table><tr><td><td width=\"20px\"></td><td width=\"40px\"><font class=\"css_list\">Z8</font></td><td width=\"20px\"></td><td><font size=\"4\" color=\"white\">Zalacz przekaznik 10A</font></td></tr></table>\x0D\x0A\
<table><tr><td><td width=\"20px\"></td><td width=\"40px\"><font class=\"css_list\">W1</font></td><td width=\"20px\"></td><td><font size=\"4\" color=\"white\">Wylacz wyjscie 1</font></td></tr></table>\x0D\x0A\
<table><tr><td><td width=\"20px\"></td><td width=\"40px\"><font class=\"css_list\">W8</font></td><td width=\"20px\"></td><td><font size=\"4\" color=\"white\">Wylacz przekaznik 10A</font></td></tr></table>\x0D\x0A\
</div></div>\x0D\x0A\
";*/

static const char Http_zapisz[]="\
<div class=\"corner-radius2\" style=\"margin-left: 0px\">\x0D\x0A\
<div class=\"corner-radius\" style=\"margin-left: 10px\">\x0D\x0A\
<br>\x0D\x0A\
 &nbsp;<button type=\"submit\" name=\"n_109_zapisz\" class=\"css_button\">Zapisz</button>\x0D\x0A\
</form>\x0D\x0A\
</div></div>\x0D\x0A\
";
static const char Http_zapisz_przeszuk[]="\
<div class=\"corner-radius2\" style=\"margin-left: 0px\">\x0D\x0A\
<div class=\"corner-radius\" style=\"margin-left: 10px\">\x0D\x0A\
<br>\x0D\x0A\
 &nbsp;<button type=\"submit\" name=\"n_109_zapisz\" class=\"css_button\">Zapisz</button>\x0D\x0A\
 <br><br><br><a href=\"/searchwifi\" class=\"shiny-button\"><strong>Skanowanie...</strong></a>\x0D\x0A\
</form>\x0D\x0A\
</div></div>\x0D\x0A\
";
static const char Http_zapisz_przeszuk_ENC[]="\
<div class=\"corner-radius2\" style=\"margin-left: 0px\">\x0D\x0A\
<div class=\"corner-radius\" style=\"margin-left: 10px\">\x0D\x0A\
<br>\x0D\x0A\
 &nbsp;<button type=\"submit\" name=\"n_109_zapisz\" class=\"css_button\">Zapisz</button>\x0D\x0A\
</form>\x0D\x0A\
</div></div>\x0D\x0A\
";
/*
  char *HttpPortRows(int *cursor);
static const char Http_start[]="\
HTTP/1.0 200 OK\x0D\x0A\
Elektronika RM\x0D\x0A\
Content-Type: text/html\x0D\x0A\
Connection: close\x0D\x0A\x0D\x0A";
 */
static const char Http_favicon[]=" ";
// Change the asset version whenever the shared CSS or JavaScript changes.

#define HTTP_JS_PATH "/ui-" HTTP_UI_VERSION ".js"
#define HTTP_HTML_HEADER "HTTP/1.0 200 OK\r\nContent-Type: text/html\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n"
#define HTTP_ASSET_HEADER(type) "HTTP/1.0 200 OK\r\nContent-Type: " type "\r\n" \
    "Cache-Control: private, max-age=31536000, immutable\r\nConnection: close\r\n\r\n"

enum { HTTP_PAGE_JS = 1701, HTTP_TT_OK, HTTP_TT_ERROR };
int HttpSaveTranslation(const char *request);
void HttpPageStartSend(void);
void SendHttpData(char *txt, int size);
char *HttpLogicParser(char *httpBuff);
void Http_cgi(char *buf);
int HttpRefreshSend(int size);
int HttpWhichPage(void);
void SprawdzZadanieGET(void);
int HttpCommandSendService(void);
void HttpDataSendService(void);
char *HttpTranslationData(int channel);
char *HttpNotificationData(int page);

char *HttpPortRows(int *cursor);
static const char Http_start[]=HTTP_HTML_HEADER;
#define HTTP_HEAD "\
<!DOCTYPE html>\x0D\x0A\
<html>\x0D\x0A\
<head><title>Sandwitch UI " HTTP_UI_VERSION "</title>\x0D\x0A\
<meta name=\"handheldFriendly\" content=\"true\" />\x0D\x0A\
<link rel=icon href=data:,>\x0D\x0A\
<script>document.addEventListener('DOMContentLoaded',function(){\
var tries=0;function loadUI(){var s=document.createElement('script');\
s.src='" HTTP_JS_PATH "';s.onerror=function(){s.remove();\
if(++tries<3)setTimeout(loadUI,250*tries);\
else document.body.insertAdjacentHTML('afterbegin','<button onclick=location.reload()>Ponow pobieranie interfejsu</button>')};\
document.head.appendChild(s)}loadUI()})</script>\r\n"

static const char HttpStyle[]=HTTP_HTML_HEADER HTTP_HEAD "</head>\r\n";

// A single cacheable request after the HTML stream closes. The ENC server
// only has one page generator and cannot serve parallel CSS and JS requests.
static const char HttpJs[]=HTTP_ASSET_HEADER("application/javascript")
"document.querySelector('link[rel=icon]').href='data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAABAAAAAQCAIAAACQkWg2AAAABGdBTUEAALGPC/xhBQAAACRJREFUOE9jZGj4z0AaAGogCZGmGuQckowf1UBkcI0GKxEBBQA55GigBl4jdAAAAABJRU5ErkJggg==';\n"
"document.head.appendChild(document.createElement('style')).textContent = `"
"\
   .c{border-width: 0px;text-decoration: none;color: #222222;font-size: 19px;background-color: #468ccf;border-radius: 10px;padding: 5px 13px 5px 13px;display:inline-block;}\x0D\x0A\
  .v{border:0px solid #c4c4c4;height:60px;width:74px;font-size:25px;color:#ffffff;background-color:#505050;}\x0D\x0A\
  .m{border-width: 0px;text-decoration: none;color: #202020;font-size: 20px;background-color: #e0e0e0;border-radius: 10px;padding: 5px 13px 5px 13px;}\x0D\x0A\
  .n{border-width: 0px;text-decoration: none;color: #202020;font-size: 18px;background-color: #e0e0e0;border-radius: 10px;padding: 5px 13px 5px 13px;}\x0D\x0A\
  .x{border-radius: 30px;float:left;width: 320px;height: 120px;padding: 1px;border: solid 4px #808080;background-color: #505050;text-align: center;overflow: auto;font-size: 40px;}\x0D\x0A\
 .y{border-radius: 0px;float:left;width: 350px;height: 150px;text-align: center;overflow: auto;}\x0D\x0A\
 .b{font-size: 21px;color: #9edf0f;display:inline-block;}\x0D\x0A\
 .a{font-size: 50px;color: #efefef;display:inline-block;}\x0D\x0A\
 .z{font-size: 30px;color: #efefef;display:inline-block;}\x0D\x0A\
\x0D\x0A\
  .textbox {\x0D\x0A\
    border: 1px solid #c4c4c4;\x0D\x0A\
    height: 20px;\x0D\x0A\
    width: 270px;\x0D\x0A\
    font-size: 17px;\x0D\x0A\
    padding: 4px 4px 4px 4px;\x0D\x0A\
	background-color: #BBBBBB;\x0D\x0A\
    background: -moz-linear-gradient(top, #FFF, #BBBBBB);\x0D\x0A\
    background: -webkit-gradient(linear, left top, left bottom, color-stop(0.0, #FFF), color-stop(1.0, #BBBBBB));\x0D\x0A\
\x0D\x0A\
    border-radius: 4px;\x0D\x0A\
    -moz-border-radius: 4px;\x0D\x0A\
    -webkit-border-radius: 4px;\x0D\x0A\
    box-shadow: 0px 0px 2px #d9d9d9;\x0D\x0A\
    -moz-box-shadow: 0px 0px 2px #d9d9d9;\x0D\x0A\
    -webkit-box-shadow: 0px 0px 2px #d9d9d9;\x0D\x0A\
	//font-family: Comic Sans MS;\x0D\x0A\
    font-size: 18px;\x0D\x0A\
}\x0D\x0A\
\x0D\x0A\
.textbox:focus {\x0D\x0A\
    outline: none;\x0D\x0A\
    border: 3px solid #7bc1f7;\x0D\x0A\
    box-shadow: 0px 0px 12px #7bc1f7;\x0D\x0A\
    -moz-box-shadow: 0px 0px 12px #7bc1f7;\x0D\x0A\
    -webkit-box-shadow: 0px 0px 12px #7bc1f7;\x0D\x0A\
}\x0D\x0A\
 \x0D\x0A\
\x0D\x0A\
  .textboxB {\x0D\x0A\
    border: 1px solid #c4c4c4;\x0D\x0A\
    color: #fff;\x0D\x0A\
    height: 20px;\x0D\x0A\
    font-size: 17px;\x0D\x0A\
    padding: 4px 4px 4px 4px;\x0D\x0A\
    border-radius: 4px;\x0D\x0A\
    font-size: 18px;\x0D\x0A\
}\x0D\x0A\
 \x0D\x0A\
\x0D\x0A\
 \x0D\x0A\
\x0D\x0A\
.shiny-button {\x0D\x0A\
  display: inline-block;\x0D\x0A\
  text-align: center;\x0D\x0A\
  border-width: 1px;\x0D\x0A\
  border-style: solid;\x0D\x0A\
  text-transform: uppercase;\x0D\x0A\
  text-decoration: none;\x0D\x0A\
  line-height: 1.1;\x0D\x0A\
  font-weight: normal;\x0D\x0A\
  font-family: sans-serif;\x0D\x0A\
  color: #FFFFFF;\x0D\x0A\
  font-size: 20px;\x0D\x0A\
  background-color: #73B10E;\x0D\x0A\
  border-color: #73B10E;\x0D\x0A\
  -webkit-border-radius: 2px;\x0D\x0A\
  -moz-border-radius: 2px;\x0D\x0A\
  border-radius: 6px;\x0D\x0A\
  padding: 3px 7px 3px 7px;\x0D\x0A\
}\x0D\x0A\
\x0D\x0A\
\x0D\x0A\
\x0D\x0A\
\x0D\x0A\
.css_button {\x0D\x0A\
    font-size: 23px;\x0D\x0A\
    font-family:Arial;\x0D\x0A\
    font-weight:normal;\x0D\x0A\
    -moz-border-radius: 26px;\x0D\x0A\
    -webkit-border-radius: 26px;\x0D\x0A\
    border-radius: 16px;\x0D\x0A\
    border: 1px solid #3866A3;\x0D\x0A\
    padding: 9px 25px;\x0D\x0A\
    text-shadow:1px 1px 0px #5E5E5E;\x0D\x0A\
    -moz-box-shadow:inset 1px 1px 0px 0px #BEE2F9;\x0D\x0A\
    -webkit-box-shadow:inset 1px 1px 0px 0px #BEE2F9;\x0D\x0A\
    box-shadow:inset 1px 1px 0px 0px #BEE2F9;\x0D\x0A\
    font-weight:normal;\x0D\x0A\
    text-decoration:none;\x0D\x0A\
    cursor: pointer;\x0D\x0A\
    background:-webkit-linear-gradient(90deg, #468ccf, #63b8ee);\x0D\x0A\
    background:-moz-linear-gradient(90deg, #468ccf, #63b8ee);\x0D\x0A\
    background:-ms-linear-gradient(90deg, #468ccf, #63b8ee);\x0D\x0A\
    background:linear-gradient(180deg, #63b8ee, #468ccf);\x0D\x0A\
    filter:progid:DXImageTransform.Microsoft.gradient(startColorstr='#63b8ee', endColorstr='#468ccf');\x0D\x0A\
    color:#FFFFFF;\x0D\x0A\
    display:inline-block;\x0D\x0A\
}\x0D\x0A\
\x0D\x0A\
\x0D\x0A\
\x0D\x0A\
\x0D\x0A\
.css-font-style{\x0D\x0A\
   font-size: 20px;\x0D\x0A\
   padding: 10px;\x0D\x0A\
   color: #ff0000;\x0D\x0A\
   border: solid 0px #000;\x0D\x0A\
   font-family: Arial, \"Helvetica Neue\", Helvetica, sans-serif;\x0D\x0A\
}\x0D\x0A\
\x0D\x0A\
\x0D\x0A\
\x0D\x0A\
.css-font-style2{\x0D\x0A\
   font-size: 20px;\x0D\x0A\
   padding: 10px;\x0D\x0A\
   color: #9edf0f;\x0D\x0A\
   border: solid 0px #000;\x0D\x0A\
   font-family: Arial, \"Helvetica Neue\", Helvetica, sans-serif;\x0D\x0A\
}\x0D\x0A\
\x0D\x0A\
\x0D\x0A\
.css_list{\x0D\x0A\
   font-size: 20px;\x0D\x0A\
   padding: 4px;\x0D\x0A\
   color: #9edf0f;\x0D\x0A\
   border: solid 0px #000;\x0D\x0A\
   font-family: Arial, \"Helvetica Neue\", Helvetica, sans-serif;\x0D\x0A\
}\x0D\x0A\
\x0D\x0A\
\x0D\x0A\
\x0D\x0A\
\x0D\x0A\
\x0D\x0A\
\x0D\x0A\
.corner-radius{\x0D\x0A\
    border-radius: 30px;\x0D\x0A\
    float:left;\x0D\x0A\
    width: 290px;\x0D\x0A\
    height: 450px;\x0D\x0A\
    padding: 1px;\x0D\x0A\
    border: solid 4px #808080;\x0D\x0A\
    background-color: #505050;\x0D\x0A\
    text-align: center;\x0D\x0A\
    overflow: auto;\x0D\x0A\
    font-family: Arial,Helvetica,sans-serif;\x0D\x0A\
    font-size: 40px;\x0D\x0A\
}\x0D\x0A\
\x0D\x0A\
\x0D\x0A\
.corner-radius3{\x0D\x0A\
    border-radius: 30px;\x0D\x0A\
    float:left;\x0D\x0A\
    width: 290px;\x0D\x0A\
    height: 540px;\x0D\x0A\
    padding: 1px;\x0D\x0A\
    border: solid 4px #808080;\x0D\x0A\
    background-color: #505050;\x0D\x0A\
    text-align: center;\x0D\x0A\
    overflow: auto;\x0D\x0A\
    font-family: Arial,Helvetica,sans-serif;\x0D\x0A\
    font-size: 40px;\x0D\x0A\
}\x0D\x0A\
\x0D\x0A\
\x0D\x0A\
\x0D\x0A\
\x0D\x0A\
\x0D\x0A\
.txt_shadow{\x0D\x0A\
   text-shadow: 1px 1px 1px #BFBFBF;\x0D\x0A\
   font-size: 37px;\x0D\x0A\
   color: #ED7300;\x0D\x0A\
   font-family: Arial Black, Gadget, sans-serif;\x0D\x0A\
}\x0D\x0A\
\x0D\x0A\
\x0D\x0A\
.corner-radius2{\x0D\x0A\
    border-radius: 0px;\x0D\x0A\
    float:left;\x0D\x0A\
    width: 320px;\x0D\x0A\
    height: 480px;\x0D\x0A\
    text-align: center;\x0D\x0A\
    overflow: auto;\x0D\x0A\
}\x0D\x0A\
\x0D\x0A\
\x0D\x0A\
.corner-radius4{\x0D\x0A\
    border-radius: 0px;\x0D\x0A\
    float:left;\x0D\x0A\
    width: 320px;\x0D\x0A\
    height: 570px;\x0D\x0A\
    text-align: center;\x0D\x0A\
    overflow: auto;\x0D\x0A\
}\x0D\x0A\
\x0D\x0A\
\x0D\x0A\
#holder {\x0D\x0A\
    width: 100%;\x0D\x0A\
}\x0D\x0A\
\x0D\x0A\
#holder > div {\x0D\x0A\
    clear: both;\x0D\x0A\
    padding: 2%;\x0D\x0A\
    margin-bottom: 20px;\x0D\x0A\
    border-bottom: 1px solid #eee;\x0D\x0A\
    float: left;\x0D\x0A\
    width: 96%;\x0D\x0A\
}\x0D\x0A\
\x0D\x0A\
label {\x0D\x0A\
    display: inline;\x0D\x0A\
}\x0D\x0A\
\x0D\x0A\
.regular-checkbox {\x0D\x0A\
    display: none;\x0D\x0A\
}\x0D\x0A\
\x0D\x0A\
.regular-checkbox + label {\x0D\x0A\
    background-color: #fafafa;\x0D\x0A\
    border: 1px solid #cacece;\x0D\x0A\
    box-shadow: 0 1px 2px rgba(0, 0, 0, 0.05), inset 0px -15px 10px -12px rgba(0, 0, 0, 0.05);\x0D\x0A\
    padding: 9px;\x0D\x0A\
    border-radius: 3px;\x0D\x0A\
    display: inline-block;\x0D\x0A\
    position: relative;\x0D\x0A\
}\x0D\x0A\
.regular-checkbox:checked + label:after {\x0D\x0A\
 content: \"\";\x0D\x0A\
 position: absolute;\x0D\x0A\
 top: 4px;\x0D\x0A\
 left: 4px;\x0D\x0A\
 height: 50%;\x0D\x0A\
 width: 50%;\x0D\x0A\
 background-color: #090;\x0D\x0A\
}\x0D\x0A\
\x0D\x0A\
\x0D\x0A\
div { margin: 20px; }\x0D\x0A\
#mainselection select {\x0D\x0A\
   border: 0;\x0D\x0A\
   color: #EEE;\x0D\x0A\
   background: #505050;\x0D\x0A\
   font-size: 20px;\x0D\x0A\
   padding: 2px 5px;\x0D\x0A\
\x0D\x0A\
}\x0D\x0A\
\x0D\x0A\
  \x0D\x0A\
.menu {\x0D\x0A\
    border: none;\x0D\x0A\
    border: 0px;\x0D\x0A\
    margin: 0px;\x0D\x0A\
    padding: 0px;\x0D\x0A\
    font-family: verdana,geneva,arial,helvetica,sans-serif;\x0D\x0A\
    font-size: 18px;\x0D\x0A\
    font-weight: bold;\x0D\x0A\
    color: #8e8e8e;\x0D\x0A\
}\x0D\x0A\
.menu ul {list-style:none;}\x0D\x0A\
.menu li {\x0D\x0A\
    float: left;\x0D\x0A\
    padding: 0px 0px 0px 0px;\x0D\x0A\
}\x0D\x0A\
.menu li a {\x0D\x0A\
    color: #666666;\x0D\x0A\
    display: block;\x0D\x0A\
    font-weight: bold;\x0D\x0A\
    line-height: 43px;\x0D\x0A\
    padding: 0px 15px;\x0D\x0A\
    text-align: center;\x0D\x0A\
    text-decoration: none;\x0D\x0A\
}\x0D\x0A\
.menu li a:hover {\x0D\x0A\
    color: #000000;\x0D\x0A\
    text-decoration: none;\x0D\x0A\
}\x0D\x0A\
.menu li ul {\x0D\x0A\
    background: #e0e0e0;\x0D\x0A\
    border-left: 2px solid #a80329;\x0D\x0A\
    border-right: 2px solid #a80329;\x0D\x0A\
    border-bottom: 2px solid #a80329;\x0D\x0A\
    display: none;\x0D\x0A\
    height: auto;\x0D\x0A\
    filter: alpha(opacity=95);\x0D\x0A\
    opacity: 0.95;\x0D\x0A\
    position: absolute;\x0D\x0A\
    width: 225px;\x0D\x0A\
    z-index: 100;\x0D\x0A\
    \x0D\x0A\
}\x0D\x0A\
.menu li:hover ul {\x0D\x0A\
    display: block;\x0D\x0A\
}\x0D\x0A\
.menu li li {\x0D\x0A\
    display: block;\x0D\x0A\
    float: none;\x0D\x0A\
    padding: 0px;\x0D\x0A\
    width: 225px;\x0D\x0A\
}\x0D\x0A\
.menu li ul a {\x0D\x0A\
    display: block;\x0D\x0A\
    font-size: 16px;\x0D\x0A\
    font-style: normal;\x0D\x0A\
    padding: 0px 10px 0px 15px;\x0D\x0A\
    text-align: left;\x0D\x0A\
}\x0D\x0A\
.menu li ul a:hover {\x0D\x0A\
    background: #949494;\x0D\x0A\
    color: #000000;\x0D\x0A\
    opacity: 1.0;\x0D\x0A\
    filter: alpha(opacity=100);\x0D\x0A\
}\x0D\x0A\
.menu #current {\x0D\x0A\
    background: url(data:image/gif;base64,R0lGODlhAQArAJEAALk1VHsMJqgDKQAAACH5BAAAAAAALAAAAAABACsAAAIHFISpy+0aCgA7) top left repeat-x;\x0D\x0A\
    color: #ffffff;\x0D\x0A\
}\x0D\x0A\
\x0D\x0A\
`;\n"
"\
\x0D\x0A\
	function enableChart()\x0D\x0A\
	{\x0D\x0A\
		if( document.getElementById('n_s_Lan_param_001').value == \"nie\")document.getElementById('n_s_Lan_ip_001').disabled=false;\x0D\x0A\
		else document.getElementById('n_s_Lan_ip_001').disabled = true;\x0D\x0A\
\x0D\x0A\
		if( document.getElementById('n_s_Lan_param_001').value == \"nie\")document.getElementById('n_s_Lan_mask_001').disabled=false;\x0D\x0A\
		else document.getElementById('n_s_Lan_mask_001').disabled = true;\x0D\x0A\
		\x0D\x0A\
		if( document.getElementById('n_s_Lan_param_001').value == \"nie\")document.getElementById('n_s_Lan_br_001').disabled=false;\x0D\x0A\
		else document.getElementById('n_s_Lan_br_001').disabled = true;\x0D\x0A\
	}\x0D\x0A\
\x0D\x0A\
\x0D\x0A\
\x0D\x0A\
 function maskujKlawisze(AEvent, AMaska)\x0D\x0A\
{\x0D\x0A\
 if (window.Event) {\x0D\x0A\
  kodKlawisza = AEvent.which;\x0D\x0A\
 }\x0D\x0A\
\x0D\x0A\
 else {\x0D\x0A\
   kodKlawisza = AEvent.keyCode;\x0D\x0A\
 }\x0D\x0A\
 if (kodKlawisza == 13) {\x0D\x0A\
  return true;  // Enter\x0D\x0A\
 };\x0D\x0A\
 if (kodKlawisza == 0) {\x0D\x0A\
  return true;  // klawisze steruj¹ce\x0D\x0A\
 };\x0D\x0A\
 if (kodKlawisza == 8) {\x0D\x0A\
  return true;  // backspace\x0D\x0A\
 };\x0D\x0A\
 klawisz = String.fromCharCode(kodKlawisza);\x0D\x0A\
 if (AMaska.indexOf(klawisz) == -1) {\x0D\x0A\
  return false;\x0D\x0A\
 } else {\x0D\x0A\
   return true;\x0D\x0A\
 }\x0D\x0A\
}\x0D\x0A\
 function dop_zakr_min_sek(element){\x0D\x0A\
   if(element.value>59){ alert('wartosc powinna miescic sie w przedziale 0 - 59'); element.value='00'; }\x0D\x0A\
}\x0D\x0A\
\x0D\x0A\
"
"const deviceId=document.getElementById('device-id');\n"
"if(deviceId) deviceId.insertAdjacentHTML('beforebegin',`<ul><li><a href='#' id='current'>Menu&nbsp;&#9660;</a><ul><li><a href='main'>Panel odczytowy</a></li><li><a href='3main'>Konfiguracja portow</a></li><li><a href='lan'>Ustawienia sieci LAN</a></li><li><a href='wifi'>Ustawienia sieci WiFi</a></li><li><a href='gsm'>Ustawienia sieci GSM</a></li><li><a href='czas'>Ustawienia czasu</a></li><li><a href='maskisms'>Numery telefonow</a></li><li><a href='maskimail'>Skrzynki e-mail</a></li><li><a href='logic'>Operacje logiczne</a></li><li><a href='rej'>Rejetrator</a></li><li><a href='Rot'>Rotacja</a></li><li><small>Nr ident. ${deviceId.textContent}</small></li></ul></li></ul>`);\n"
#include "forms_ui.inc"
#include "translation_ui.inc"
#include "notifications_ui.inc"
#include "ports_ui.inc"
;

static const char HttpMenuEsp[]="\           
<body bgcolor=\"000000\">\x0D\x0A\
\x0D\x0A\
<table><tr><td>\x0D\x0A\
	 <div class='menu'>\x0D\x0A\
	 <ul>\x0D\x0A\
	<li><a href='#' id='current'>Menu&nbsp;&#9660;</a>\x0D\x0A\
	   <ul>\x0D\x0A\
	    <div id=\"tu_menu\"> </div>\x0D\x0A\
        <br><font size=\"1\" color='#777'>Nr ident. &nbsp;&nbsp;v_nrident       </font>\x0D\x0A\ 
	   </ul>\x0D\x0A\
	  </li>\x0D\x0A\
	<br>\x0D\x0A\
	</ul>\x0D\x0A\
	</div>\x0D\x0A\
	<br>\x0D\x0A\
	</td>\x0D\x0A\
	<td width=\"10px\"></td>\x0D\x0A\
	<td><button class=\"n\">v_gdz&nbsp;&nbsp;v_date  </button></td>\x0D\x0A\
	<td width=\"10px\"></td>\x0D\x0A\
	<td><button class=\"n\">GSM:&nbsp;v_zasgsm%</button></td>\x0D\x0A\
	<td width=\"10px\"></td>\x0D\x0A\
	<td>v_czolinforej                                                              </td>\x0D\x0A\
	</tr></table>\x0D\x0A\            
\x0D\x0A\
<form method=\"get\" action=\"lpc.cgi/A117\" data-ajax=\"false\">\x0D\x0A\
\x0D\x0A\		
";




static const char HttpMenu2Esp[]="\
<body bgcolor=\"000000\">\x0D\x0A\
\x0D\x0A\
<table><tr><td>\x0D\x0A\
	 <div class='menu'>\x0D\x0A\
	 <ul>\x0D\x0A\
	<li><a href='#' id='current'>Menu&nbsp;&#9660;</a>\x0D\x0A\
	   <ul>\x0D\x0A\
	    <div id=\"tu_menu\"> </div>\x0D\x0A\
        <br><font size=\"1\" color='#777'>Nr ident. &nbsp;&nbsp;v_nrident       </font>\x0D\x0A\ 
	   </ul>\x0D\x0A\
	  </li>\x0D\x0A\
	<br>\x0D\x0A\
	</ul>\x0D\x0A\
	</div>\x0D\x0A\
	<br>\x0D\x0A\
	</td>\x0D\x0A\
	<td width=\"10px\"></td>\x0D\x0A\
    <td><button class=\"n\"><div id=\"tu_zgr\"> Trwa analiza danych ... </div></button></td>\x0D\x0A\
	<td width=\"10px\"></td>\x0D\x0A\
	<td><button class=\"n\"><div id=\"tu_gsm\"> -- </div></button></td>\x0D\x0A\
	<td width=\"10px\"></td>\x0D\x0A\
	<td>v_czolinforej                                                              </td>\x0D\x0A\
	</tr></table>\x0D\x0A\
\x0D\x0A\
";



static const char HttpMain_1[]="\
<form method=\"get\" action=\"lpc.cgi/A117\" data-ajax=\"false\">\x0D\x0A\
\x0D\x0A\
<div class=\"corner-radius4\" style=\"margin-left: 0px; width: 330px; height: 980px;\">\x0D\x0A\
<div class=\"corner-radius3\" style=\"margin-left: 10px; width: 300px; height: 950px;\">\x0D\x0A\
<table><tr><td width=\"30px\"></td><td><font class=\"css-font-style\" style=\"font-family: Courier\"><b>Nazwa Portu Nr:</b></font></td></tr></table>\x0D\x0A\
<table><tr><td><font class=\"css_list\">1.</font><input type=\"text\" class=\"textbox\" style=\"width:240px;\" name=\"n_s_Port_nazwa1_000\" size=\"30\" maxlength=\"30\" value=\"\"                               ></td></tr></table>\x0D\x0A\
<table><tr><td><font class=\"css_list\">2.</font><input type=\"text\" class=\"textbox\" style=\"width:240px;\" name=\"n_s_Port_nazwa2_000\" size=\"30\" maxlength=\"30\" value=\"\"                               ></td></tr></table>\x0D\x0A\
<table><tr><td><font class=\"css_list\">3.</font><input type=\"text\" class=\"textbox\" style=\"width:240px;\" name=\"n_s_Port_nazwa3_000\" size=\"30\" maxlength=\"30\" value=\"\"                               ></td></tr></table>\x0D\x0A\
<table><tr><td><font class=\"css_list\">4.</font><input type=\"text\" class=\"textbox\" style=\"width:240px;\" name=\"n_s_Port_nazwa4_000\" size=\"30\" maxlength=\"30\" value=\"\"                               ></td></tr></table>\x0D\x0A\
<table><tr><td><font class=\"css_list\">5.</font><input type=\"text\" class=\"textbox\" style=\"width:240px;\" name=\"n_s_Port_nazwa5_000\" size=\"30\" maxlength=\"30\" value=\"\"                               ></td></tr></table>\x0D\x0A\
<table><tr><td><font class=\"css_list\">6.</font><input type=\"text\" class=\"textbox\" style=\"width:240px;\" name=\"n_s_Port_nazwa6_000\" size=\"30\" maxlength=\"30\" value=\"\"                               ></td></tr></table>\x0D\x0A\
<table><tr><td><font class=\"css_list\">7.</font><input type=\"text\" class=\"textbox\" style=\"width:240px;\" name=\"n_s_Port_nazwa7_000\" size=\"30\" maxlength=\"30\" value=\"\"                               ></td></tr></table>\x0D\x0A\
<table><tr><td><font class=\"css_list\">8.</font><input type=\"text\" class=\"textbox\" style=\"width:240px;\" name=\"n_s_Port_nazwa8_000\" size=\"30\" maxlength=\"30\" value=\"\"                               ></td></tr></table>\x0D\x0A\
<table><tr><td><font class=\"css_list\">9.</font><input type=\"text\" class=\"textbox\" style=\"width:240px;\" name=\"n_s_Port_nazwa9_000\" size=\"30\" maxlength=\"30\" value=\"\"                               ></td></tr></table>\x0D\x0A\
<table><tr><td><font class=\"css_list\">10.</font><input type=\"text\" class=\"textbox\" style=\"width:240px;\" name=\"n_s_Port_nazwa10_000\" size=\"30\" maxlength=\"30\" value=\"\"                               ></td></tr></table>\x0D\x0A\
<table><tr><td><font class=\"css_list\">11.</font><input type=\"text\" class=\"textbox\" style=\"width:240px;\" name=\"n_s_Port_nazwa11_000\" size=\"30\" maxlength=\"30\" value=\"\"                               ></td></tr></table>\x0D\x0A\
<table><tr><td width=\"80px\"></td><td><button type=\"submit\" name=\"n_109_zapisz\" class=\"css_button\" style=\"padding: 2px 17px;\" >Zapisz</button></td></tr></table>\x0D\x0A\
</div></div>\x0D\x0A\
</form>\x0D\x0A\
<div class=\"corner-radius4\" style=\"margin-left: 0px; width: 330px; height: 980px;\">\x0D\x0A\
<div class=\"corner-radius3\" style=\"margin-left: 10px; width: 300px; height: 950px;\">\x0D\x0A\
<table><tr><td><font class=\"css-font-style\" style=\"font-family: Courier\"><b>Tryb Pracy Portu nr:</b></font><br></td></tr></table>\x0D\x0A\
\x0D\x0A\
";
/*static const char HttpMain_2[]="\
<table><tr><td><form name=\"wybor2\" method=\"get\"  action=\"lpc.cgi/A117\" data-ajax=\"false\">\x0D\x0A\
<div id=\"mainselection\">\x0D\x0A\
<select name=\"n_GPIO_val_02\">\x0D\x0A\
<option value=\"00b\"          >2 &nbsp;Przekaznik</option>\x0D\x0A\
<option value=\"02b\"          >2 &nbsp;Temperatura</option>\x0D\x0A\
<option value=\"09b\"          >2 &nbsp;Temperatura Wilgotnosc</option>\x0D\x0A\
<option value=\"10b\"          >2 &nbsp;Timer</option>\x0D\x0A\
<option value=\"11b\"          >2 &nbsp;Termostat</option>\x0D\x0A\
<option value=\"04b\"          >2 &nbsp;Czujniki zwar-rozwar</option>\x0D\x0A\
<option value=\"01b\"          >2 &nbsp;Sterowanie PWM</option>\x0D\x0A\
<option value=\"05b\"          >2 &nbsp;Pomiar Napiecia 0-10V</option>\x0D\x0A\
<option value=\"06b\"          >2 &nbsp; -- -- -- </option>\x0D\x0A\
</select></div>\x0D\x0A\
</form></td></tr></table>\x0D\x0A\
\x0D\x0A\
<table><tr><td><form name=\"wybor3\" method=\"get\"  action=\"lpc.cgi/A117\" data-ajax=\"false\">\x0D\x0A\
<div id=\"mainselection\">\x0D\x0A\
<select name=\"n_GPIO_val_03\">\x0D\x0A\
<option value=\"00c\"          >3 &nbsp;Przekaznik</option>\x0D\x0A\
<option value=\"02c\"          >3 &nbsp;Temperatura</option>\x0D\x0A\
<option value=\"09c\"          >3 &nbsp;Temperatura Wilgotnosc</option>\x0D\x0A\
<option value=\"10c\"          >3 &nbsp;Timer</option>\x0D\x0A\
<option value=\"11c\"          >3 &nbsp;Termostat</option>\x0D\x0A\
<option value=\"04c\"          >3 &nbsp;Czujniki zwar-rozwar</option>\x0D\x0A\
<option value=\"01c\"          >3 &nbsp;Sterowanie PWM</option>\x0D\x0A\
<option value=\"05c\"          >3 &nbsp;Pomiar Napiecia 0-10V</option>\x0D\x0A\
<option value=\"06c\"          >3 &nbsp; -- -- -- </option>\x0D\x0A\
</select></div>\x0D\x0A\
</form></td></tr></table>\x0D\x0A\
\x0D\x0A\
<table><tr><td><form name=\"wybor4\" method=\"get\"  action=\"lpc.cgi/A117\" data-ajax=\"false\">\x0D\x0A\
<div id=\"mainselection\">\x0D\x0A\
<select name=\"n_GPIO_val_04\">\x0D\x0A\
<option value=\"00d\"          >4 &nbsp;Przekaznik</option>\x0D\x0A\
<option value=\"02d\"          >4 &nbsp;Temperatura</option>\x0D\x0A\
<option value=\"09d\"          >4 &nbsp;Temperatura Wilgotnosc</option>\x0D\x0A\
<option value=\"10d\"          >4 &nbsp;Timer</option>\x0D\x0A\
<option value=\"11d\"          >4 &nbsp;Termostat</option>\x0D\x0A\
<option value=\"04d\"          >4 &nbsp;Czujniki zwar-rozwar</option>\x0D\x0A\
<option value=\"01d\"          >4 &nbsp;Sterowanie PWM</option>\x0D\x0A\
<option value=\"05d\"          >4 &nbsp;Pomiar Napiecia 0-10V</option>\x0D\x0A\
<option value=\"06d\"          >4 &nbsp; -- -- -- </option>\x0D\x0A\
</select></div>\x0D\x0A\
</form></td></tr></table>\x0D\x0A\
\x0D\x0A\
";*/
static const char HttpMain_3[]="\
<table><tr><td width=\"80px\"></td><td><A HREF=\"javascript:zaladuj()\" class=\"css_button\" style=\"padding: 2px 17px;\">Zapisz Tryb</a></td></tr></table>\x0D\x0A\
</div></div>\x0D\x0A\
<div class=\"corner-radius4\" style=\"margin-left: 0px; width: 370px; height:   (<<<<*)   \">\x0D\x0A\
<div class=\"corner-radius3\" style=\"margin-left: 10px; width: 340px; height:  (>>>>*)   \">\x0D\x0A\
<table><tr><td><font size=\"4\" color=\"73B10E\"><b>Ustaw</b></font></td><td width=\"50px\"></td><td><font size=\"4\" color=\"f0f0f0\"><b>Odczyty</b></font></td></tr></table>\x0D\x0A\
";



static const char HttpWsk_0[]="\
  ";
static const char HttpWsk_1[]="\
  ";
static const char HttpWsk_2[]="\
  ";
static const char HttpWsk_3[]="\
  ";
static const char HttpWsk_4[]="\
  ";
static const char HttpWsk_5[]="\
  ";
static const char HttpWsk_6[]="\
  ";
static const char HttpWsk_7[]="\
  ";
static const char HttpWsk_8[]="\
  ";
#endif


#ifdef _LoRa
static const char HttpMapaLora_1agh[]="\
<!DOCTYPE html PUBLIC \"-//WAPFORUM//DTD XHTML Mobile 1.2//EN\"\"http://www.openmobilealliance.org/tech/DTD/xhtml-mobile12.dtd\">\x0D\x0A\
<html>\x0D\x0A\
<head>\x0D\x0A\
<meta name=\"handheldFriendly\" content=\"true\" />\x0D\x0A\
<link rel=\"shortcut icon\" href=\"data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAABAAAAAQCAIAAACQkWg2AAAABGdBTUEAALGPC/xhBQAAACRJREFUOE9jZGj4z0AaAGogCZGmGuQckowf1UBkcI0GKxEBBQA55GigBl4jdAAAAABJRU5ErkJggg==\">\x0D\x0A\
</head>\x0D\x0A\
<body>\x0D\x0A\
<table><tr><td><td width=\"200px\"></td><td width=\"400px\"><div id=\"tu_nagl01a\"><font size='6' color='white'>.</font></div></td><td width=\"100px\"></td><td width=\"400px\"><div id=\"tu_nagl01b\"><font size='6' color='white'>.</font></div></td></tr></table>\x0D\x0A\
 <div id=\"tu_menu\"><center><font size=\"5\" color=\"blue\">Wgrywam obraz ... prosze czekac</font></center></div>\x0D\x0A\
<div style=\"position: relative; width: 1600px; height: 500px;\">\x0D\x0A\
<img src=\"data:image/png;base64,";

static const char HttpMapaLora_2agh[]="\x0D\x0A\
 <div id=\"tu_ds1\"></div>\x0D\x0A\	
 <div id=\"tu_ds2\"></div>\x0D\x0A\
 <div id=\"tu_ds3\"></div>\x0D\x0A\
 <div id=\"tu_ds4\"></div>\x0D\x0A\
 <div id=\"tu_ds5\"></div>\x0D\x0A\
 <div id=\"tu_ds6\"></div>\x0D\x0A\
 <div id=\"tu_ds7\"></div>\x0D\x0A\
 <div id=\"tu_ds8\"></div>\x0D\x0A\
 <div id=\"tu_ds9\"></div>\x0D\x0A\
 <div id=\"tu_ds10\"></div>\x0D\x0A\
 <div id=\"tu_ds11\"></div>\x0D\x0A\
 <div id=\"tu_ds12\"></div>\x0D\x0A\
 <div id=\"tu_ds13\"></div>\x0D\x0A\
 <div id=\"tu_ds14\"></div>\x0D\x0A\
 <div id=\"tu_ds15\"></div>\x0D\x0A\
 <div id=\"tu_ds16\"></div>\x0D\x0A\
 <div id=\"tu_ds17\"></div>\x0D\x0A\
 <div id=\"tu_ds18\"></div>\x0D\x0A\
 <div id=\"tu_ds19\"></div>\x0D\x0A\
 <div id=\"tu_ds20\"></div>\x0D\x0A\
 <div id=\"tu_ds21\"></div>\x0D\x0A\
 <div id=\"tu_ds22\"></div>\x0D\x0A\
 <div id=\"tu_ds23\"></div>\x0D\x0A\
 </body>\x0D\x0A\
\x0D\x0A\
\x0D\x0A\
 <script>\x0D\x0A\
 var nr_pwm; var val_pwm; var i,j,wst;  var txt=[];\x0D\x0A\
 wst=0;\x0D\x0A\
 var now=0,wsk5s=0,wsk5sA=0,wsk6s=0,wsk6sA=0;void setInterval(function(){now++;if(now==2){wst=0;} if(wsk5s>0) wsk5s++; if(wsk6s>0) wsk6s++; if(wsk5sA>0) wsk5sA++; if(wsk6sA>0) wsk6sA++; },500);\x0D\x0A\
\x0D\x0A\
 var myVar = setInterval(loadXMLDoc, 1000       );\x0D\x0A\
 var kula_czerw=[];   kula_czerw[0]=\"<div style='transform:rotate(270deg); -webkit-transform:rotate(270deg); -moz-transform:rotate(270deg); -o-transform:rotate(270deg); width: 49px; height: 19px; background-color:red;    color:black; font-size:15px; font-family:arial'><u style='color:red'>    <span style='color: white; font-weight: bold'> &nbsp;\";\x0D\x0A\
 var kula_pomar=[];   kula_pomar[0]=\"<div style='transform:rotate(270deg); -webkit-transform:rotate(270deg); -moz-transform:rotate(270deg); -o-transform:rotate(270deg); width: 49px; height: 19px; background-color:orange; color:black; font-size:15px; font-family:arial'><u style='color: orange'><span style='color: black; font-weight: bold'> &nbsp;\";	\x0D\x0A\
 var kula_niebi=[];   kula_niebi[0]=\"<div style='transform:rotate(270deg); -webkit-transform:rotate(270deg); -moz-transform:rotate(270deg); -o-transform:rotate(270deg); width: 49px; height: 19px; background-color:blue;   color:white; font-size:15px; font-family:arial'><u style='color:blue'>   <span style='color: white; font-weight: bold'> &nbsp;\";\x0D\x0A\
 var kula_szary=[];   kula_szary[0]=\"<div style='transform:rotate(270deg); -webkit-transform:rotate(270deg); -moz-transform:rotate(270deg); -o-transform:rotate(270deg); width: 49px; height: 19px; background-color:gray;   color:white; font-size:15px; font-family:arial'><u style='color:gray'>   <span style='color: white; font-weight: bold'> &nbsp;\";\x0D\x0A\
 var kula_zielo=[];   kula_zielo[0]=\"<div style='transform:rotate(270deg); -webkit-transform:rotate(270deg); -moz-transform:rotate(270deg); -o-transform:rotate(270deg); width: 49px; height: 19px; background-color:#ae0;   color:black; font-size:15px; font-family:arial'><u style='color:#ae0'>   <span style='color: black; font-weight: bold'> &nbsp;\";\x0D\x0A\		
";

static const char HttpMapaLora_2agh_esp[]="\x0D\x0A\
 <div id=\"tu_ds1\"></div>\x0D\x0A\	
 <div id=\"tu_ds2\"></div>\x0D\x0A\
 <div id=\"tu_ds3\"></div>\x0D\x0A\
 <div id=\"tu_ds4\"></div>\x0D\x0A\
 <div id=\"tu_ds5\"></div>\x0D\x0A\
 <div id=\"tu_ds6\"></div>\x0D\x0A\
 <div id=\"tu_ds7\"></div>\x0D\x0A\
 <div id=\"tu_ds8\"></div>\x0D\x0A\
 <div id=\"tu_ds9\"></div>\x0D\x0A\
 <div id=\"tu_ds10\"></div>\x0D\x0A\
 <div id=\"tu_ds11\"></div>\x0D\x0A\
 <div id=\"tu_ds12\"></div>\x0D\x0A\
 <div id=\"tu_ds13\"></div>\x0D\x0A\
 <div id=\"tu_ds14\"></div>\x0D\x0A\
 <div id=\"tu_ds15\"></div>\x0D\x0A\
 <div id=\"tu_ds16\"></div>\x0D\x0A\
 <div id=\"tu_ds17\"></div>\x0D\x0A\
 <div id=\"tu_ds18\"></div>\x0D\x0A\
 <div id=\"tu_ds19\"></div>\x0D\x0A\
 <div id=\"tu_ds20\"></div>\x0D\x0A\
 <div id=\"tu_ds21\"></div>\x0D\x0A\
 <div id=\"tu_ds22\"></div>\x0D\x0A\
 <div id=\"tu_ds23\"></div>\x0D\x0A\
 </body>\x0D\x0A\
\x0D\x0A\
\x0D\x0A\
 <script>\x0D\x0A\
 var nr_pwm; var val_pwm; var i,j,wst;  var txt=[];\x0D\x0A\
 wst=0;\x0D\x0A\
 var now=0,wsk5s=0,wsk5sA=0,wsk6s=0,wsk6sA=0;void setInterval(function(){now++;if(now==2){wst=0;} if(wsk5s>0) wsk5s++; if(wsk6s>0) wsk6s++; if(wsk5sA>0) wsk5sA++; if(wsk6sA>0) wsk6sA++; },500);\x0D\x0A\
 \x0D\x0A\
 var myVar = setInterval(loadXMLDoc, 5000       );\x0D\x0A\
 var kula_czerw=[];   kula_czerw[0]=\"<div style='transform:rotate(270deg); -webkit-transform:rotate(270deg); -moz-transform:rotate(270deg); -o-transform:rotate(270deg); width: 49px; height: 19px; background-color:red;    color:black; font-size:15px; font-family:arial'><u style='color:red'>    <span style='color: white; font-weight: bold'> &nbsp;\";\x0D\x0A\
 var kula_pomar=[];   kula_pomar[0]=\"<div style='transform:rotate(270deg); -webkit-transform:rotate(270deg); -moz-transform:rotate(270deg); -o-transform:rotate(270deg); width: 49px; height: 19px; background-color:orange; color:black; font-size:15px; font-family:arial'><u style='color: orange'><span style='color: black; font-weight: bold'> &nbsp;\";	\x0D\x0A\
 var kula_niebi=[];   kula_niebi[0]=\"<div style='transform:rotate(270deg); -webkit-transform:rotate(270deg); -moz-transform:rotate(270deg); -o-transform:rotate(270deg); width: 49px; height: 19px; background-color:blue;   color:white; font-size:15px; font-family:arial'><u style='color:blue'>   <span style='color: white; font-weight: bold'> &nbsp;\";\x0D\x0A\
 var kula_szary=[];   kula_szary[0]=\"<div style='transform:rotate(270deg); -webkit-transform:rotate(270deg); -moz-transform:rotate(270deg); -o-transform:rotate(270deg); width: 49px; height: 19px; background-color:gray;   color:white; font-size:15px; font-family:arial'><u style='color:gray'>   <span style='color: white; font-weight: bold'> &nbsp;\";\x0D\x0A\
 var kula_zielo=[];   kula_zielo[0]=\"<div style='transform:rotate(270deg); -webkit-transform:rotate(270deg); -moz-transform:rotate(270deg); -o-transform:rotate(270deg); width: 49px; height: 19px; background-color:#ae0;   color:black; font-size:15px; font-family:arial'><u style='color:#ae0'>   <span style='color: black; font-weight: bold'> &nbsp;\";\x0D\x0A\		
";

static const char HttpMapaLora_2agh_b[]="\
 var kula_czerwD=[];   kula_czerwD[0]=\"<div style='transform:rotate(270deg); -webkit-transform:rotate(270deg); -moz-transform:rotate(270deg); -o-transform:rotate(270deg); width: 50px; height: 28px; background-color:red;    color:black; font-size:15px; font-family:arial'><u style='color:red'>    <span style='color: white; font-weight: bold'> &nbsp;\";\x0D\x0A\
 var kula_pomarD=[];   kula_pomarD[0]=\"<div style='transform:rotate(270deg); -webkit-transform:rotate(270deg); -moz-transform:rotate(270deg); -o-transform:rotate(270deg); width: 50px; height: 28px; background-color:orange; color:black; font-size:15px; font-family:arial'><u style='color: orange'><span style='color: black; font-weight: bold'> &nbsp;\";	\x0D\x0A\
 var kula_niebiD=[];   kula_niebiD[0]=\"<div style='transform:rotate(270deg); -webkit-transform:rotate(270deg); -moz-transform:rotate(270deg); -o-transform:rotate(270deg); width: 50px; height: 28px; background-color:blue;   color:white; font-size:15px; font-family:arial'><u style='color:blue'>   <span style='color: white; font-weight: bold'> &nbsp;\";\x0D\x0A\
 var kula_szaryD=[];   kula_szaryD[0]=\"<div style='transform:rotate(270deg); -webkit-transform:rotate(270deg); -moz-transform:rotate(270deg); -o-transform:rotate(270deg); width: 50px; height: 28px; background-color:gray;   color:white; font-size:15px; font-family:arial'><u style='color:gray'>   <span style='color: white; font-weight: bold'> &nbsp;\";\x0D\x0A\
 var kula_zieloD=[];   kula_zieloD[0]=\"<div style='transform:rotate(270deg); -webkit-transform:rotate(270deg); -moz-transform:rotate(270deg); -o-transform:rotate(270deg); width: 50px; height: 28px; background-color:#ae0;   color:black; font-size:15px; font-family:arial'><u style='color:#ae0'>   <span style='color: black; font-weight: bold'> &nbsp;\";\x0D\x0A\	
";

static const char HttpMapaLora_3agh_a[]="\
 var kula_zieloMS=[];   kula_zieloMS[0]=\"<img src='data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAB4AAAATCAYAAACHrr18AAAAAXNSR0IArs4c6QAAAARnQU1BAACxjwv8YQUAAAAgY0hSTQAAeiYAAICEAAD6AAAAgOgAAHUwAADqYAAAOpgAABdwnLpRPAAAAAlwSFlzAAAOxAAADsQBlSsOGwAAAfhJREFUSEtjLMzL/79h/RqGgMAQBnoAkF0gwKgoK/2fHhai2wG3eMpJJrrZn2P+j4Fp4dKldLMQ2SImI1NzcPyCXEFPwMTNwcEQGx9LTzvBdjEtWjifwdDIGOzrPR1BdHMAOHHde/SEAeSAhtpaBnISGTHRBPKYS8U6sMdA6lkampvBHFERUZJ9C7MQZIaikhKDpIQ0A78AP9ycjx8+Mjx/8ZTh/r17DBfOXURJR4z/gQCk8vDhgwzx0dFE+RjZwuDwSAZQOiEEvv74wbB25XKwA0CFCNP2rVvAelhZWAjphQcTKNgu37rDEBefSJSlII0gx4HUN3d2gNMTPI6J8THIpyBNlTXVDKKiogyvX79muHHjGl4HgzykrKIGVo8MwN4EBcOXT5/xGgALXpilIMUgS0HRQwwAObhv4gS4UnA5CQqG3bv2ENQ/dfoMDJcT1ARVAIpXUM6BAXiqRtRQkCSPDGBB7Ontg9cekK8MjPThamAJCSYAyq6g1G9ra8/AAErVoKoRlJ+3PpPFikFy586eASlFAYcOHQDrg2EMBUCB27duo6hZuGAeWBkTKIEQUx/LyMoRDFVQWkEHKqoqWPUxtbe0EkxUoCBET5XYND1//AScUEGegdHI8QrSY2VlC9ZKVEMAVDKB8iA6gGVBgkEBVQBKnLB0AgAlGRXjB+VAQwAAAABJRU5ErkJggg=='>\";\x0D\x0A\	
 var txt=[];\x0D\x0A\
 var txt1=[];\x0D\x0A\
 var txt2=[];\x0D\x0A\
 var txt3=[];\x0D\x0A\
 var txt4=[];\x0D\x0A\
 var txt5=[];\x0D\x0A\
 var ccol=[];\x0D\x0A\
 \x0D\x0A\
 function loadXMLDoc_PK()\x0D\x0A\
 { var xmlhttp;    \x0D\x0A\
   if (window.XMLHttpRequest) xmlhttp=new XMLHttpRequest();\x0D\x0A\
   else xmlhttp=new ActiveXObject(\"Microsoft.XMLHTTP\"); \x0D\x0A\  
   xmlhttp.onreadystatechange=function()\x0D\x0A\
   { if (xmlhttp.readyState==4 && xmlhttp.status==200){\x0D\x0A\
	  txt= xmlhttp.responseText;\x0D\x0A\
	  if(txt[0]=='<'){\x0D\x0A\
       if(nr_pwm==1) document.getElementById(\"tu_sens01\").innerHTML=xmlhttp.responseText;\x0D\x0A\ 
       if(nr_pwm==2) document.getElementById(\"tu_sens02\").innerHTML=xmlhttp.responseText;\x0D\x0A\ 
       if(nr_pwm==3) document.getElementById(\"tu_sens03\").innerHTML=xmlhttp.responseText;\x0D\x0A\ 
       if(nr_pwm==4) document.getElementById(\"tu_sens04\").innerHTML=xmlhttp.responseText;\x0D\x0A\  
       if(nr_pwm==5) document.getElementById(\"tu_sens05\").innerHTML=xmlhttp.responseText;\x0D\x0A\  
       if(nr_pwm==6) document.getElementById(\"tu_sens06\").innerHTML=xmlhttp.responseText;\x0D\x0A\  
       if(nr_pwm==7) document.getElementById(\"tu_sens07\").innerHTML=xmlhttp.responseText;\x0D\x0A\  
       if(nr_pwm==8) document.getElementById(\"tu_sens08\").innerHTML=xmlhttp.responseText;\x0D\x0A\  
       if(nr_pwm==9) document.getElementById(\"tu_sens09\").innerHTML=xmlhttp.responseText;\x0D\x0A\   
       if(nr_pwm==10) document.getElementById(\"tu_sens10\").innerHTML=xmlhttp.responseText;\x0D\x0A\   
       if(nr_pwm==11) document.getElementById(\"tu_sens11\").innerHTML=xmlhttp.responseText;\x0D\x0A\    
       if(nr_pwm==12) document.getElementById(\"tu_sens12\").innerHTML=xmlhttp.responseText;\x0D\x0A\    
       if(nr_pwm==13) document.getElementById(\"tu_sens13\").innerHTML=xmlhttp.responseText;\x0D\x0A\    
       if(nr_pwm==14) document.getElementById(\"tu_sens14\").innerHTML=xmlhttp.responseText;\x0D\x0A\    
       if(nr_pwm==15) document.getElementById(\"tu_sens15\").innerHTML=xmlhttp.responseText;\x0D\x0A\    
       if(nr_pwm==16) document.getElementById(\"tu_sens16\").innerHTML=xmlhttp.responseText;\x0D\x0A\    
       if(nr_pwm==17) document.getElementById(\"tu_sens17\").innerHTML=xmlhttp.responseText;\x0D\x0A\    
       if(nr_pwm==18) document.getElementById(\"tu_sens18\").innerHTML=xmlhttp.responseText;\x0D\x0A\    
       if(nr_pwm==19) document.getElementById(\"tu_sens19\").innerHTML=xmlhttp.responseText;\x0D\x0A\      
       if(nr_pwm==20) document.getElementById(\"tu_sens20\").innerHTML=xmlhttp.responseText;\x0D\x0A\       
       if(nr_pwm==21) document.getElementById(\"tu_sens21\").innerHTML=xmlhttp.responseText;\x0D\x0A\ 
	  }\x0D\x0A\
    }\x0D\x0A\
   }\x0D\x0A\
";

static const char HttpMapaLora_3agh_b[]="\		
     if(nr_pwm==1) xmlhttp.open(\"GET\",\"/mobile/aghpk001\", true);\x0D\x0A\ 
     if(nr_pwm==2) xmlhttp.open(\"GET\",\"/mobile/aghpk002\", true);\x0D\x0A\
     if(nr_pwm==3) xmlhttp.open(\"GET\",\"/mobile/aghpk003\", true);\x0D\x0A\
     if(nr_pwm==4) xmlhttp.open(\"GET\",\"/mobile/aghpk004\", true);\x0D\x0A\
     if(nr_pwm==5) xmlhttp.open(\"GET\",\"/mobile/aghpk005\", true);\x0D\x0A\
     if(nr_pwm==6) xmlhttp.open(\"GET\",\"/mobile/aghpk006\", true);\x0D\x0A\
     if(nr_pwm==7) xmlhttp.open(\"GET\",\"/mobile/aghpk007\", true);\x0D\x0A\
     if(nr_pwm==8) xmlhttp.open(\"GET\",\"/mobile/aghpk008\", true);\x0D\x0A\
     if(nr_pwm==9) xmlhttp.open(\"GET\",\"/mobile/aghpk009\", true);\x0D\x0A\
     if(nr_pwm==10) xmlhttp.open(\"GET\",\"/mobile/aghpk010\", true);\x0D\x0A\
     if(nr_pwm==11) xmlhttp.open(\"GET\",\"/mobile/aghpk011\", true);\x0D\x0A\
     if(nr_pwm==12) xmlhttp.open(\"GET\",\"/mobile/aghpk012\", true);\x0D\x0A\
     if(nr_pwm==13) xmlhttp.open(\"GET\",\"/mobile/aghpk013\", true);\x0D\x0A\
     if(nr_pwm==14) xmlhttp.open(\"GET\",\"/mobile/aghpk014\", true);\x0D\x0A\
     if(nr_pwm==15) xmlhttp.open(\"GET\",\"/mobile/aghpk015\", true);\x0D\x0A\
     if(nr_pwm==16) xmlhttp.open(\"GET\",\"/mobile/aghpk016\", true);\x0D\x0A\
     if(nr_pwm==17) xmlhttp.open(\"GET\",\"/mobile/aghpk017\", true);\x0D\x0A\
     if(nr_pwm==18) xmlhttp.open(\"GET\",\"/mobile/aghpk018\", true);\x0D\x0A\
     if(nr_pwm==19) xmlhttp.open(\"GET\",\"/mobile/aghpk019\", true);\x0D\x0A\
     if(nr_pwm==20) xmlhttp.open(\"GET\",\"/mobile/aghpk020\", true);\x0D\x0A\
     if(nr_pwm==21) xmlhttp.open(\"GET\",\"/mobile/aghpk021\", true);\x0D\x0A\
     xmlhttp.send();\x0D\x0A\
   }\x0D\x0A\
     function xpk1(){now=0;nr_pwm=1;loadXMLDoc_PK();}\x0D\x0A\
     function xpk2(){now=0;nr_pwm=2;loadXMLDoc_PK();}\x0D\x0A\
     function xpk3(){now=0;nr_pwm=3;loadXMLDoc_PK();}\x0D\x0A\
     function xpk4(){now=0;nr_pwm=4;loadXMLDoc_PK();}\x0D\x0A\
     function xpk5(){now=0;nr_pwm=5;loadXMLDoc_PK();}\x0D\x0A\
     function xpk6(){now=0;nr_pwm=6;loadXMLDoc_PK();}\x0D\x0A\
     function xpk7(){now=0;nr_pwm=7;loadXMLDoc_PK();}\x0D\x0A\
     function xpk8(){now=0;nr_pwm=8;loadXMLDoc_PK();}\x0D\x0A\
     function xpk9(){now=0;nr_pwm=9;loadXMLDoc_PK();}\x0D\x0A\
     function xpk10(){now=0;nr_pwm=10;loadXMLDoc_PK();}\x0D\x0A\
     function xpk11(){now=0;nr_pwm=11;loadXMLDoc_PK();}\x0D\x0A\
     function xpk12(){now=0;nr_pwm=12;loadXMLDoc_PK();}\x0D\x0A\
     function xpk13(){now=0;nr_pwm=13;loadXMLDoc_PK();}\x0D\x0A\
     function xpk14(){now=0;nr_pwm=14;loadXMLDoc_PK();}\x0D\x0A\
     function xpk15(){now=0;nr_pwm=15;loadXMLDoc_PK();}\x0D\x0A\
     function xpk16(){now=0;nr_pwm=16;loadXMLDoc_PK();}\x0D\x0A\
     function xpk17(){now=0;nr_pwm=17;loadXMLDoc_PK();}\x0D\x0A\
     function xpk18(){now=0;nr_pwm=18;loadXMLDoc_PK();}\x0D\x0A\
     function xpk19(){now=0;nr_pwm=19;loadXMLDoc_PK();}\x0D\x0A\
     function xpk20(){now=0;nr_pwm=20;loadXMLDoc_PK();}\x0D\x0A\
     function xpk21(){now=0;nr_pwm=21;loadXMLDoc_PK();}\x0D\x0A\
     \x0D\x0A\
    function loadXMLDoc()\x0D\x0A\
    { now=0;\x0D\x0A\
      var xmlhttp;\x0D\x0A\
      if (window.XMLHttpRequest) xmlhttp=new XMLHttpRequest();\x0D\x0A\
      else xmlhttp=new ActiveXObject(\"Microsoft.XMLHTTP\");\x0D\x0A\
      xmlhttp.onreadystatechange=function()\x0D\x0A\
      { if (xmlhttp.readyState==4 && xmlhttp.status==200)\x0D\x0A\
        {\x0D\x0A\
          txt=xmlhttp.responseText;\x0D\x0A\
 ";

static const char HttpMapaLora_4agh[]="\		
     }}\x0D\x0A\
    xmlhttp.open(\"GET\",\"/Sensagh.txt\", true);\x0D\x0A\
    xmlhttp.send();\x0D\x0A\
 var ds1=[]; ds1[0]=\"DS-1 &nbsp; 'Olimp'\";\x0D\x0A\
 var ds2=[]; ds2[0]=\"DS-2 &nbsp; 'Babilon'\";\x0D\x0A\
 var ds3=[]; ds3[0]=\"DS-3 &nbsp; 'Akropol'\";\x0D\x0A\
 var ds4=[]; ds4[0]=\"DS-4 &nbsp; 'Filutek'\";\x0D\x0A\
 var ds5=[]; ds5[0]=\"DS-5 &nbsp; 'Strumyk' &nbsp; portiernia\";\x0D\x0A\
 var ds6=[]; ds6[0]=\"DS-6 &nbsp; 'Bratek'\";\x0D\x0A\
 var ds7=[]; ds7[0]=\"DS-7 &nbsp; 'Zascianek'\";\x0D\x0A\
 var ds8=[]; ds8[0]=\"DS-8 &nbsp; 'Stokrotka'\";\x0D\x0A\
 var ds9=[]; ds9[0]=\"DS-9 &nbsp; 'Omega'\";\x0D\x0A\
 var ds10=[]; ds10[0]=\"DS-10 &nbsp; 'Hajduczek'\";\x0D\x0A\
 var ds11=[]; ds11[0]=\"DS-11 &nbsp; 'Bonus'\";\x0D\x0A\
 var ds12=[]; ds12[0]=\"DS-12 &nbsp; 'Promyk'\";\x0D\x0A\
 var ds13=[]; ds13[0]=\"DS-13 &nbsp; 'Straszny Dwor'\";\x0D\x0A\
 var ds14=[]; ds14[0]=\"DS-14 &nbsp; 'Kapitol'\";\x0D\x0A\
 var ds15=[]; ds15[0]=\"DS-15 &nbsp; 'Maraton'\";\x0D\x0A\
 var ds16=[]; ds16[0]=\"DS-16 &nbsp; 'Itaka'\";\x0D\x0A\
 var ds17=[]; ds17[0]=\"DS-17 &nbsp; 'Arkadia'\";\x0D\x0A\
 var ds18=[]; ds18[0]=\"DS-18 &nbsp; ''\";\x0D\x0A\
 var ds19=[]; ds19[0]=\"DS-19 &nbsp; ''\";\x0D\x0A\
 var ds20=[]; ds20[0]=\"DS-20 &nbsp; 'Alfa'\";\x0D\x0A\
 var ds21=[]; ds21[0]=\"DS-21 &nbsp; 'Budynek Administracyjny'\";\x0D\x0A\
 var ds22=[]; ds22[0]=\"DS-5 &nbsp; 'Strumyk' &nbsp; pokoj\";\x0D\x0A\
 var ds23=[]; ds23[0]=\"DS-5 &nbsp; 'Strumyk' &nbsp; sekretariat\";\x0D\x0A\
 var ko1=[]; ko1[0]=\" &nbsp; kod obiektu: 7947\";\x0D\x0A\
 var ko2=[]; ko2[0]=\" &nbsp; kod obiektu: 7956\";\x0D\x0A\
 var ko3=[]; ko3[0]=\" &nbsp; kod obiektu: 7955\";\x0D\x0A\
 var ko4=[]; ko4[0]=\" &nbsp; kod obiektu: 7877\";\x0D\x0A\
 var ko5=[]; ko5[0]=\" &nbsp; kod obiektu: 7873\";\x0D\x0A\
 var ko6=[]; ko6[0]=\" &nbsp; kod obiektu: 7876\";\x0D\x0A\
 var ko7=[]; ko7[0]=\" &nbsp; kod obiektu: 7872\";\x0D\x0A\
 var ko8=[]; ko8[0]=\" &nbsp; kod obiektu: 7896\";\x0D\x0A\
 var ko9=[]; ko9[0]=\" &nbsp; kod obiektu: 7933\";\x0D\x0A\
 var ko10=[]; ko10[0]=\" &nbsp; kod obiektu: 7895\";\x0D\x0A\
 var ko11=[]; ko11[0]=\" &nbsp; kod obiektu: 7857\";\x0D\x0A\
 var ko12=[]; ko12[0]=\" &nbsp; kod obiektu: 7821\";\x0D\x0A\
 var ko13=[]; ko13[0]=\" &nbsp; kod obiektu: 7871\";\x0D\x0A\
 var ko14=[]; ko14[0]=\" &nbsp; kod obiektu: 7954\";\x0D\x0A\
 var ko15=[]; ko15[0]=\" &nbsp; kod obiektu: 7894\";\x0D\x0A\
 var ko16=[]; ko16[0]=\" &nbsp; kod obiektu: 7824\";\x0D\x0A\
 var ko17=[]; ko17[0]=\" &nbsp; kod obiektu: 7869\";\x0D\x0A\
 var ko18=[]; ko18[0]=\" &nbsp; kod obiektu: 7935\";\x0D\x0A\
 var ko19=[]; ko19[0]=\" &nbsp; kod obiektu: 7934\";\x0D\x0A\
 var ko20=[]; ko20[0]=\" \";\x0D\x0A\
 var ko21=[]; ko21[0]=\" \";\x0D\x0A\
 var ko22=[]; ko22[0]=\" \";\x0D\x0A\
 var ko23=[]; ko23[0]=\" \";\x0D\x0A\
";
//static const char HttpImg[]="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";

static const char Http_DSalfa[]="\
 var kula_czerwDA=[];   kula_czerwDA[0]=\"<img src='data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAPgAAABPCAYAAADGHgjGAAAAAXNSR0IArs4c6QAAAARnQU1BAACxjwv8YQUAAAAgY0hSTQAAeiYAAICEAAD6AAAAgOgAAHUwAADqYAAAOpgAABdwnLpRPAAAAAlwSFlzAAAOxAAADsQBlSsOGwAAEApJREFUeF7tXXuMVUcZH5Zlu+VZCKQ2sSa7hQ1pWhSwQWuQBigNwWiBCtYGkVoDao3a/rFtuiRN2Aa3sWjT+iBpRGz6WCzQNqzEZSElpK9oqQIaskt3o5AiWUJdFnFZdlvPb+79zs6de869c95n7/kmOdm7987r+838Zr755ps5Yz6xguCQCQR6e3tF33/6xPnz58TVoSExrrpaTJ9+vZhy3RQxY8aMTGCQNSHHMMEru8n/OzAgdre+JP569G/i1b2vlBT28S1bxLfWb6hsQDImHRO8ght8f9s+caC9wyb23SvvcZVWJf8vf/0b8eUlS8WE2toKRicbojHBK7CdoYpvbX7CJjZm5ttvXyhmzprpKi3S7P/jPvH45s0yDgaD7z/4YMk0FQhdxYnEBK+wJlXJDZKu+cbXxRe++CVjKd8/+p54fufz9uDQfvANJrkxeumJiKUZNDAjgv9+5w65hksi3LlsqVi+4iuBiyZ1NXBGPjIISwa9aKd2IVUb5N729C9kEjT25f5++Xn8pEmOqjfFwe8ImxsfKanaP9r0WKSGOdQHdUgqbGn5aShLlFNdp8Svnn02ETHQ74wI/tCPflzWQBOVBGpHDVJGJcigy+8mk2osA1FubRhRzZ0MaZj1F8yfW5D97ldfE/8+e1b84HubHGGP2iCn1ztI2/tJ++5774cygGFiccPQT728pAF3PBH8L59c6yX/wHE/P+Z/IqyOhNkO68skZAhrkHIjOMkEvFCWOvuUI7i+XkcZKuY0iCDfpj1tsgphtotbJ1HrHWebNa9aISezsAiOJc/qu7+WWL+rCsxCziAVCIB0CDCMmVq/QSLVGIf0sKCrW2VQxUHucltsqQAhhZW4cmUg0VoxwROFP9zCMfOWspSrpWHmVtfZNHPr9g44wHxu3mfDrSjnFhsCTPDYoI6uIJq9GxoajAvRZ+5SSyFssSFAfeUwuhAwInipEZwbPT0NftNMM4LDHqGq3OXsHNAKWE1PTzt7qUlZgpNxCpliptAfdBT1Oya8F/jDiwsCmviTw9BIziwoHem8uKdy+4bXZnHk5EpwWP9gQVU9mzDS73zhBQHnB2yj4HmxtVVaXckNEoTnThBH04VTBtoLbV0ukBZHlvRy8fn3dCDgSHDs3cG0j8YHcbFlAKcJjPQLFy6Shpy58+bLB15S+B6/Ix6pcrQuTIeYlV+LIIYwtDWMbiaB29UEpfTEKSI4VHLamMfMDOKaqH4QCfEQH1stIDo6A8/m8TS2F09DVeOi2sEP3STEuSdtUh+OUxqBAoJDVSOVHGo4rc3eeftNqa7jwWenAJc8DA54es/32lsrvH8qIttm8jNr05ob++VqQLtDc3MLNIDENWCb7uWnneDXXJPsiTzbkw0EXbbkDokXZmB1P1R1iXTyyiJvnYIOY83+2Lb55tq18ms/Iz95ZvnpyHrD03loP/UI0onClMFNJvr+eOepIieXUp5sTm6UTnkgf+oDwC9KmfRBx2/f8dtm5MmGfl4J/c4mODWgTm4ApVrS9S0VdWAgUGF8w/ocgTqRH2JFsd7zUw+/nQXpopDBrT4q7hSnnKuq7s/uNIBTG5O7apwyqS6yQdrBNC0R3DS+abwk+h2wkyo6GpBUaRz0Nw1Hjhy2Z31KA6s6kRvfIT9aj5vmq8ZDWoAT9Cl12YGfenlJE5YMOgYkE/09fvyYl2rJuOSKSgnRD0B6Nbz11hH5r2pBj0omVUaUmdQSL2h/0+Xw3DAhJZAEpwbE7G269oHVdf199xVUA1to+tlj5LfynpUyXlzrt5CwGTXZEPGwjja1hpNwMIyC5GoAqTDoI0ADUPfNRw0oXFGJQJXagKazNxpfP14IcmMLzSnMu22B/Dqp0TgLbU0qIFxQ0aZeAkiOpZcacIYZ7UxnspPUgLzIwnELEag6e/qM/AYNaDJ7w1ilH2AvRW7kjXy5g0Tf9cgHAZcsUgD28E+gZ/Xaex0rgh0TigNDG46cQrPDoIzBgx1com+/KEqo6u/vk/maWgzR4PpMPHv2zVHUjfP0iICqqmMdTTM5Zmh6Sg3iahwMEqyae2yAFEavwq0dQYOpk0TQcjh9eQRIVccgDPXaxA1VzVV3UY7b+lteQo7hBYGyh01MMsNIj600DulAAKQkdR1uqJjNyxEd623EU12UmdzpaM8gtaiaOm2q5/R00ERNCJKT5dVzhpwgdASgrquzORGdvA3VvyA2nJxo6cVr7tCbI7EMq/DqGgRTX2ZYW+mgiW44S+r2yMTQGwUFq/uxIDAdF1X/0qEi2tseBWJxFQ0RqMJ7qSh43V5xcpJwUtWRL2+RGbZIhNFKOW9gxmdLeYTgJ5R1FSyntF47+ud3PVXDyUnCSVXv/MffZb68pvMEL0dmBAIjII1s69avkxntfWVvaE4SqkcV3pTBgRFgBOJHQBIca+pSs7i6Pndaq8NJQl2PQx2HRxUCjpfSGi9+8bhERiDbCNjbZHiHFQL8y/UtFfiSg8B4KJ4OGzyfYICjB44zyIeOi/L6LtsdjaVPBgGb4DgkQv7I+hU+8DHHTS143F5kBw8pzOTqg3wQ2E01mcYtLHWVmHi6S0w73S7GzxGiuqnd+mz9v2OV78rV7EB+Dnms2Z77Xj7bRY1RCcX16/7XGdH92zVGqTmSMwIFji6qqo3DJDgO6ieQNxSRm2fvYhRtcthEIELkCOgUbFLm02x7+n7h/sZvPYdO8XF3ca7DH3Q6FHWLGH+Y6tMlpjTdYt4N5jSKKU8tVuLXiWoXeQozda5fzwcnzcvmmEUIFHmyYZammRzqOi5s8LJ9hm0y8oZihwk/Pa5O1LZZ5DrcKKqV5BgQJm+s0zKcI570PMP1iKFyx8bnrBDj6keKGnvnioK6lJRqdr0YKyMcEpdunCUu3LhMXC5XXkGGBvXzA2tG0zi6qmImx9lwBFzAiLdTwttJ3rdmnQMnwuOvfHG8NQjg9/rPfNo+oMBbYoY9qvs5cVESIfdc6sinq39ATKCZ05oVr83fwzH48Ejcn7WfMyykONpQZ49r2pqfPCBJOtxxSAwjVv0SUWM0C/uuTlHCUvULr5TKz8nVFx13stE1yICBvKCguhPh8Rf/YxBQ30vN5PbfcQY3jJB87MYflly/fti2VdTfv8t/YSBx5wkt/SpRIweTHnH158+Iq1KtrxPjvlpeTZfLDls9X5xb85MmUrAuz6v/mpbiJEh3l6fpPxAWlZi45GETugZZvRqIPtO6WveO4vV28G4yuP9QPpP8+vVYV24mtULNUx7XxHZ1TojLizD7bxSD+G7XxpzGoI8Pa+7KDSrdB8XgsRNi8EBupvekphdBYBnQCtbl+QiWljLZNvIV1w8a4XeDjV/BG2OU5+DpNBm5M9IMzTN1RK1/sjtP6DpRNRtl7BGXHibSW2TbuFdaqLd9J3exZZihZnnOQDZ8oE0MWX+HXj9orKZD+7hg1zO/Bl/UYuVjGdA6Cpcidryl+QElTCE4LxsBTwRn3BJEQM64K8WAagmfs050H24yN4CVrb6inr+eV92PtXlS052LsGbnDV2iVt0xcJrRy9aPI3hFgAnuFbE44tuW6B7xccEuEamxijGubpOoDWurmNRza80tLfmSkHtFbd6i7l9Nxx53i+F+eBwAZ6cMJngK25rUZBi63La0Bjc0iuP5uo9tKG8AMxFzpFyX2Naa2ddgYg8ctHWmqvImNeM4fhFggvtFLqJ0sERPzG+JDW9/JmcQkxZozSPMIs2t+ToUW8L9VI7UcyHUrbjc9l1jrh5WqFnu3/NNrVXZwcSPCJymCAEmeNKdApZkZW1K5BYdjaKvObcOrm6Ag0t+24ni0hq246FiS7gPmaqbNuVV6ENisMhyvUcM0v68ZRQz957LV8Q2Go7IYMvpo66cxBwBJrg5VjHF7BEDK6xZc8Meu7yh5mXi4vZix5Rz7U8G3genQqpuynvJdfzJnq1VgUe27haLu7yu+Y+1iD5lFwD5Dm9/zrGcmEDOTDFM8ISaWm4pKR5sI5+dXTtBcj1+S9uHodXero8ysBRknt83Rx1ob9oxjR0vv99OmSjpkUdfc0velVWLF5pEnBEQsF8+WAoO9c2SccIWxUvu4t67j0IGvQ0qUSaSkV8+6I9x9AbYSAneuet3snYNa77tq5bqa2pNL4V0Kghn09Py+uAgcqiypUWmsORxkw3fxzmA6a8PDiJfGtooEoITsT+68JGYOHmSmDhhorhyZcAz0UFw/XXFvkYKKxG9AjnOzoK6himDLnuSmpXTa6b9to1bOriqJkVwnMOAq3bQgKPTOF2ZRL+zXx8cVAg1Pch9dchyTuzslIdQcOQUr7XFd/987WVB5A+zzLTnFWQWSKtsved7I62alyPKkVYkYOaY2JIMoRnZQFxJYIvYILX6Xit8JqJDWMTjwAgwAtEjEJjgIDYeqOO4PZWIDfWg/eAb8qETaPht18t/kDM6pYteRC6BEcguAr4JTjM2oANp6Uw4ERs3w8ycNVM++ExEp3PlSINBIatqe3a7HEseJwK+CE4qNmZiEJUue4BBDLergtR6IKIjDl3RjEEBsz4TPc4m57KyhIBngoPcRGyo3HJGtkiLl8bjqqdS758GsIiDGZ2uhEJ6IjoZ4niNnqUuyLJGiYAngmOPkNbZ6qxtQmxdCFwJ9WJrq/018oMhDvmH8c7yKEHjvBmB0YKAJ4KDhPpLBLEF5HdLAxZ3PdCMjsGEAyPACARDwBPB6fWydA8bilYJT7esulVJ/33G9JwjgdNbL/lut2ANy6kZASDgieDlSLe79SV5y6r64kEVZv13eLlxYAQYgegQ8ETwoNWoRI+uoJhwekYgSgRiJTic7zkwAoxAfAhEQvDxk1j1jq8JuSRGwB2BSAh+9vQZaVnXH1bRuSsyAvEiEAnBly25Q77eSH/0LbZ4ReXSGIHsIRAJwbGd5vRkD16WmBFIFoFICP5o02PSHVV/6LXEyYrMpTMC2UEgEoKzkS07HYglTTcCkRD8cn9/uqXm2jECGUEgEoJnBDsWkxFIPQKxEpy3yVLfH7iCFYZAKATXz4C7rcHJk43X6BXWi1ic1CIQCsHpuOjqtfcKXDfrdulDud9TixJXjBEYpQiEQvDNjY8I3NGNv1ubn5CfnR79d1zwwIERYASiQyAQwekcN10E4fVvdGJxzowAIwAEAhGcIHS6sMHLd9wUjIAbAnTlNiPkDwFPry6KG2y60BF3vgUN9JqfJGRAmfDqCzskKVNYr5RywwR2HZxlQIizzei8RFivLjpy5LC8azAJOYCbJ4KH3UFN8gurIxEZTMoMO07UBA+7vib5hdUuJgQ3qU/YcXCPv9P1317L2d+2T94anEQwJvg7b78p7y6fOm1qbPXEFcqXLvaLWQ2zQwEaL4HDba24JmpcdXVscgC3T91wg5g7b37oZSbVLsBv+vTrQ2mXUqCAHHG3F/odwrzbFpS9AtykQU91nRJdnSdj5Q7qRf3u/5BL/Gn3X9BfAAAAAElFTkSuQmCC'>\";\x0D\x0A\
 var kula_pomarDA=[];   kula_pomarDA[0]=\"<img src='data:image/png;base64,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'>\";\x0D\x0A\
 var kula_niebiDA=[];   kula_niebiDA[0]=\"<img src='data:image/png;base64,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'>\";\x0D\x0A\
 var kula_szaryDA=[];   kula_szaryDA[0]=\"<img src='data:image/png;base64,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'>\";\x0D\x0A\
 var kula_zieloDA=[];   kula_zieloDA[0]=\"<img src='data:image/png;base64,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'>\";\x0D\x0A\	
 ";

 static const char Http_MS[]="\
 var kula_czerwMS=[];   kula_czerwMS[0]=\"<img src='data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAB4AAAATCAYAAACHrr18AAAAAXNSR0IArs4c6QAAAARnQU1BAACxjwv8YQUAAAAgY0hSTQAAeiYAAICEAAD6AAAAgOgAAHUwAADqYAAAOpgAABdwnLpRPAAAAAlwSFlzAAAOxAAADsQBlSsOGwAAAgNJREFUSEtjLMzL/79h/RqGgMAQBnoAkF0gwKgoK/2fHhai2wG3+Mx/TrrZb8L4nYFp4dKldLMQ2SImI1NzcPyCXEFPwMTNwcEQGx9LTzvBdjErKco3eHh6MTx88IjhkKYag9312zR3xCzGP5BUfe/RE4ZFC+czNNTWMpCTyIiJJlB01qzbCvYUSD1LQ3MzmCMqIkqyT2EWgsxQVFJikJSQZuAX4Ieb8/HDR4bnL54y3L93j+HCuYso6YjxPxCAVB4+fJAhPjqaKB8jWxgcHskASieEwNcfPxjWrlwOdgCoEGHavnULWA8rCwshvfBgAgXb5Vt3GOLiE4myFKQR5DiQ+ubODnAugscxMT4G+RSkqbKmmkFUVJTh9evXDDduXMPrYJCHlFXUwOqRAdiboGD48ukzXgNgwQuzFKQYZCkoeogBIAf3TZwAV8oEC4bdu/YQ1D91+gwMlxPUBFUAildQzoEBeKqG11DQJI9sICyIPb198NoD8pWBkT5cDSwhwQRA2RWU+m1t7RkYQKkaVDWC8vNbGRWsGCR37uwZkFIUcOjQAbA+GMZQABS4fes2ipqFC+aBlTGBEggx9bGMrBzBUAWlFXSgoqqCVR9Te0srwUQFCkL0VIlN0/PHT8AJFeQZGI0cryA9Vla2YK1ENQRAJRMoD6IDWBYkGBRQBaDECUsnAGj9FBnHyhb/AAAAAElFTkSuQmCC'>\";\x0D\x0A\
 var kula_pomarMS=[];   kula_pomarMS[0]=\"<img src='data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAB4AAAATCAYAAACHrr18AAAAAXNSR0IArs4c6QAAAARnQU1BAACxjwv8YQUAAAAgY0hSTQAAeiYAAICEAAD6AAAAgOgAAHUwAADqYAAAOpgAABdwnLpRPAAAAAlwSFlzAAAOxAAADsQBlSsOGwAAAfVJREFUSEtjLMzL/79h/RqGgMAQBnoAkF0gwKgoK/2fHhai2wG3+F6bNt3sV6q6ysC0cOlSulmIbBGTkak5OH5BrqAnYOLm4GCIjY+lp51gu5gWLZzPYGhkDPZ10WlNujkAnLjuPXrCAHJAQ20tAzmJjJhoAnmsz/Q62GMg9SwNzc1gjqiIKMm+hVkIMkNRSYlBUkKagV+AH27Oxw8fGZ6/eMpw/949hgvnLqKkI8b/QABSefjwQYb46GiifIxsYXB4JAMonRACX3/8YFi7cjnYAaBChGn71i1gPawsLIT0woMJFGyXb91hiItPJMpSkEaQ40Dqmzs7wOkJHsfE+BjkU5CmyppqBlFRUYbXr18z3LhxDa+DQR5SVlEDq0cGYG+CguHLp894DYAFL8xSkGKQpaDoIQaAE9fECXClTLBg2L1rD0H9U6fPwHA5QU1QBaB4BeUcGICnakQNBUnyyAAWxJ7ePnjtAfnKwEgfrgaWkGACoOwKSv22tvYMDKBUDaoaQfn5/2I3rBgkd+7sGZBSFHDo0AGwPhjGUAAUuH3rNoqahQvmgZUxgRIIMfWxjKwcwVAFpRV0oKKqglUfU3tLK8FEBQpC9FSJTdPzx0/ACRXkGRiNHK8gPVZWtmCtRDUEQCUTKA+iA1gWJBgUUAWgxAlLJwB+xRWsWFxj/gAAAABJRU5ErkJggg=='>\";\x0D\x0A\
 var kula_niebiMS=[];   kula_niebiMS[0]=\"<img src='data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAB4AAAATCAYAAACHrr18AAAAAXNSR0IArs4c6QAAAARnQU1BAACxjwv8YQUAAAAgY0hSTQAAeiYAAICEAAD6AAAAgOgAAHUwAADqYAAAOpgAABdwnLpRPAAAAAlwSFlzAAAOxAAADsQBlSsOGwAAAfBJREFUSEtjLMzL/79h/RqGgMAQBnoAkF0gwKgoK/2fHhai2wG3+P7jJ3SzX1FWhoFp4dKldLMQ2SImI1NzcPyCXEFPwMTNwcEQGx9LTzvBdjEtWjifwdDIGOzrwrwCujkAnLjuPXrCAHJAQ20tAzmJjJhoAnmsf9IEsMdA6lkampvBHFERUZJ9C7MQZIaikhKDpIQ0A78AP9ycjx8+Mjx/8ZTh/r17DBfOXURNR/+h4NChA/8hefo/QQxSB8ILF8z7/+X7d5gReGmQOpB6UIEFtmfbls1gDcePHSHKYpAmkGZiLUR3DUgfSD88jg8fPsgQHx2NN45BQQuKq8qaagZRUVGG169fM9y4cQ1vFLGysDAoq6iB1SMDFhDn648fDF8+fcZrACw+YZaCFIMsBTmWGABycN9ESOICZycQAcrLu3ftIah/6vQZGC4nqAmqAFQ5gHIODMBTNayG6p+EaRQsiD29ffDaA/KVgZE+XA0oJcNqI5AgKLuCUr+trT0oDf9HpDQcKRqUoM6dPYORamE5AZbKsSXr27dugxMtck4AqWMCJRBi6mMZWTmCoQpKK+hARVUFqz6m9pZWgokKFIToqRKbpufAqhVkOcgzMBo5XkF6rKxswVqJagiASqa4+EQMu2BZkGBQQBWAEicsnQAAZA6Zze/RskcAAAAASUVORK5CYII='>\";\x0D\x0A\
 var kula_szaryMS=[];   kula_szaryMS[0]=\"<img src='data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAB4AAAATCAYAAACHrr18AAAAAXNSR0IArs4c6QAAAARnQU1BAACxjwv8YQUAAAAgY0hSTQAAeiYAAICEAAD6AAAAgOgAAHUwAADqYAAAOpgAABdwnLpRPAAAAAlwSFlzAAAOxAAADsQBlSsOGwAAAe1JREFUSEtjLMzL/79h/RqGgMAQBnoAkF0gwKgoK/2fHhai2wG3OC4phW72L5o3h4Fp4dKldLMQ2SImI1NzcPyCXEFPwMTNwcEQGx9LTzvBdjEtWjifwdDIGOzrT+8/0M0B4MR179ETBpADGmprGchJZMREE8hjfIICYI+B1LM0NDeDOaIioiT7FmYhyAxFJSUGSQlpBn4Bfrg5Hz98ZHj+4inD/Xv3GC6cu4iSjhj/AwFI5eHDBxnio6OJ8jGyhcHhkQygdEIIfP3xg2HtyuVgB4AKEabtW7eA9bCysBDSCw8mULBdvnWHIS4+kShLQRpBjgOpb+7sAKcneBwT42OQT0GaKmuqGURFRRlev37NcOPGNbwOBnlIWUUNrB4ZgL0JCoYvnz7jNQAWvDBLQYpBloKihxgAcnDfxAlwpUywYNi9aw9B/VOnz8BwOUFNUAWgeAXlHBiAp2p8NRQsiD29ffDaA/KVgZE+XA0sIcEEQNkVlPptbe0ZWEARXpRfAJaD5TNsphNTuiEHJciMuHgGhqycHAY3Zwe4kaCsBbKYCZRAiKmPZWTlCIYqKK2gAxVVFaz6mNpbWgkmKlAQoqdKbJqeP34CTqggz8Bo5HgF6bGysgVrJaohACqZQFGCDmBZkGBQQBWAEicsnQAA3gPMQ9NsmhwAAAAASUVORK5CYII='>\";\x0D\x0A\
 ";
#endif


/*
  <style>
­iv { margin: 20px; }
#tu_xxx {
    padding: 15px 12px;
    margin-top: 11px;
    border-radius: 6px;
    background:   url('data:image/png;base64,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');
}
</style>
 */

#endif /* HTTP_H_ */
