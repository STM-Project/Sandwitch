#include "session_log.h"
#include <assert.h>

char sessionTrace[32768];
void dbg3(char *line)
{
    size_t n=strlen(sessionTrace);
    assert(n+strlen(line)<sizeof sessionTrace);
    assert(strcmp(line,"*"));
    strcpy(sessionTrace+n,line);
}
