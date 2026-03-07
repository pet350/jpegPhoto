#include "jpegPhoto.h"
#include "help.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


int main(int argc, char *argv[]) {
    CMDOPTS CMD = {0};
    LDAP_DATA DATA = {0};

    /* Defaults */
    DATA.LDAP_VER = 3;
    DATA.SCOPE = LDAP_SCOPE_SUBTREE;
    DATA.LDAP_TCP_PORT = 389;
    DATA.ATTRIBUTE = copyString("jpegPhoto");
    CMD.PHOTO_FILE = copyString("photo.jpg");
    CMD.CONFIG_FILE = copyString("/etc/jpegPhoto.conf");

    if (argc == 1) {
        printf("Usage: %s --name=XXX [--get|--post]. Try --help for info.\n", argv[0]);
        return 0;
    }

    /* First Pass: Load Config if provided */
    for (int i = 1; i < argc; i++) {
        if (strncmp(argv[i], "--config=", 9) == 0) {
            free(CMD.CONFIG_FILE);
            CMD.CONFIG_FILE = copyString(argv[i] + 9);
        }
    }
    LOAD_CONFIG(CMD.CONFIG_FILE, &DATA);

    /* Second Pass: Handle Command Line Overrides */
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0) { SHOW_HELP(); return 0; }
        if (strcmp(argv[i], "--verbose") == 0) CMD.BOL_VERBOSE = TRUE;
        if (strcmp(argv[i], "--brief") == 0)   CMD.BOL_BRIEF = TRUE;
        if (strcmp(argv[i], "--get") == 0)     CMD.BOL_GET = TRUE;
        if (strcmp(argv[i], "--post") == 0)    CMD.BOL_POST = TRUE;
        if (strcmp(argv[i], "--optimize") == 0) {
            CMD.BOL_OPTIMIZE = TRUE;
            CMD.TARGET_W = 120; CMD.TARGET_H = 120;
        }
        if (strcmp(argv[i], "--export") == 0) CMD.BOL_EXPORT = TRUE;
	if (strcmp(argv[i], "--import") == 0) CMD.BOL_IMPORT = TRUE;

        if (strncmp(argv[i], "--name=", 7) == 0)      CMD.USER_NAME = copyString(argv[i] + 7);
        if (strncmp(argv[i], "--photo=", 8) == 0)     { free(CMD.PHOTO_FILE); CMD.PHOTO_FILE = copyString(argv[i] + 8); }
        if (strncmp(argv[i], "--host=", 7) == 0)      { free(DATA.LDAP_HOST); DATA.LDAP_HOST = copyString(argv[i] + 7); }
        if (strncmp(argv[i], "--port=", 7) == 0)      DATA.LDAP_TCP_PORT = atoi(argv[i] + 7);
        if (strncmp(argv[i], "--bind-dn=", 10) == 0)  { free(DATA.BIND_DN); DATA.BIND_DN = copyString(argv[i] + 10); }
        if (strncmp(argv[i], "--bind-pw=", 10) == 0)  { free(DATA.BIND_PW); DATA.BIND_PW = copyString(argv[i] + 10); }
        if (strncmp(argv[i], "--base-dn=", 10) == 0)  { free(DATA.BASE_DN); DATA.BASE_DN = copyString(argv[i] + 10); }
        if (strncmp(argv[i], "--dn=", 5) == 0)        { free(DATA.TARGET_DN); DATA.TARGET_DN = copyString(argv[i] + 5); }
        if (strncmp(argv[i], "--attribute=", 12) == 0) { free(DATA.ATTRIBUTE); DATA.ATTRIBUTE = copyString(argv[i] + 12); }

        if (strncmp(argv[i], "--resize=", 9) == 0) {
            char *dim = strdup(argv[i] + 9);
            char *x = strchr(dim, 'x');
            if (x) {
                *x = '\0';
                CMD.TARGET_W = atoi(dim);
                CMD.TARGET_H = atoi(x + 1);
            }
            free(dim);
        }
    }

    /* Build LDAP Filter if name provided */
    if (CMD.USER_NAME && !DATA.TARGET_DN) {
        char f[512];
        //snprintf(f, sizeof(f), "(&(objectClass=user)(sAMAccountName=%s))", CMD.USER_NAME);
        snprintf(f, sizeof(f), "(&(objectClass=user)(|(sAMAccountName=%s)(cn=%s)))", CMD.USER_NAME, CMD.USER_NAME);
        DATA.FILTER = copyString(f);
    }

    /* Run the engine */
    char *dn = LDAP_CONNECT_AND_FIND(&DATA, &CMD);

    if (CMD.BOL_IMPORT) {
        IMPORT_ALL_PHOTOS(&DATA, &CMD);
    } else if (CMD.BOL_EXPORT) {
        EXPORT_ALL_PHOTOS(&DATA, &CMD);
    } else {
       // Current single-user logic
       if (dn) {
           if (CMD.BOL_GET)  GET_PHOTO(&DATA, &CMD, dn);
           if (CMD.BOL_POST) POST_PHOTO(&DATA, &CMD, dn);
           free(dn);
        }
    }
    if (DATA.IO) ldap_unbind_s(DATA.IO);
    return 0;
}
