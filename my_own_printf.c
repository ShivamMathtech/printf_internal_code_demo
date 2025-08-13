#include<stdio.h>
#include <stdarg.h>
int myprintf(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int r = vfprintf(stdout, fmt, ap);
    va_end(ap);
    return r;
}

int main(int argc,char*vargs[]){
myprintf("Hello world");
return 0;
}