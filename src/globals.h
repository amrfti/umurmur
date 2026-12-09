#ifndef UMURMUR_GLOBALS_H
#define UMURMUR_GLOBALS_H

#include <sys/utsname.h>

#define SYSTEM_STRING_LEN (sizeof(((struct utsname){0}).sysname) + \
                           sizeof(((struct utsname){0}).machine) + 2)

extern char system_string[SYSTEM_STRING_LEN], version_string[64];
extern int bindport, bindport6;
extern char *bindaddr, *bindaddr6;

#endif // UMURMUR_GLOBALS_H
