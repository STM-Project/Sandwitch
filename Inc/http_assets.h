#ifndef HTTP_ASSETS_H
#define HTTP_ASSETS_H
extern const char HttpJs[], HttpPlotJs[], HttpClimate[], HttpScope[];
int HttpGzipLength(const char *fragment);
int HttpFragmentLength(const char *fragment);
#endif
