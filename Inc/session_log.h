#ifndef SESSION_LOG_H
#define SESSION_LOG_H
#include <stdio.h>
#include <string.h>
extern void dbg3(char *text);

// Only fixed event labels and numeric status codes. Never log wire payloads.
static void sessionLog(const char *service, const char *event, unsigned code)
{
    char line[88];
    if(code) snprintf(line,sizeof line,"[%s] %s %u\r\n",service,event,code);
    else snprintf(line,sizeof line,"[%s] %s\r\n",service,event);
    dbg3(line);
}

static inline void httpStatusLog(const unsigned char *data,unsigned len)
{
    if(len<12 || memcmp(data,"HTTP/1.",7) || data[8]!=' ') return;
    unsigned status=0;
    for(unsigned i=9;i<12;i++){
        if(data[i]<'0' || data[i]>'9') return;
        status=status*10+data[i]-'0';
    }
    sessionLog("HTTP",status==401 ? "Wymagana autoryzacja" : "Odpowiedz",status);
}
#endif
