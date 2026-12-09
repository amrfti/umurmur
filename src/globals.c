/*
 * Process-wide globals that are set from the command line and used by the
 * server and client modules. Keeping them in a separate translation unit
 * allows the unit tests to link the real implementation code without main().
 */
#include "globals.h"

char system_string[SYSTEM_STRING_LEN], version_string[64];
int bindport;
int bindport6;
char *bindaddr;
char *bindaddr6;
