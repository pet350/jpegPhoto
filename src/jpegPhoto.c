#include "jpegPhoto.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void SHOW_HELP(char *PROG_NAME) {
    printf("\n%s%s (v1.6 Multi-Module)%s\n", CLB, PROG_NAME, CN);
    printf("%s************************** Actions ****************************%s\n", CB, CN);
    printf("  --get\t\t\tDownload JPEG from LDAP\n");
    printf("  --post\t\tPost JPEG Data to LDAP from a file\n");
    printf("  --name=XXX\t\tUsername of the LDAP Account we're managing\n");
    printf("\n%s************************** Boolean Switches ********************%s\n", CB, CN);
    printf("  --help\t\tDisplay this help message\n");
    printf("  --verbose\t\tEnable Verbose output\n");
    printf("  --brief\t\tDisplay minimal text to screen\n");
    printf("  --bw\t\t\tDo not colorize text\n");
    printf("\n%s************************** Optional Arguments ******************%s\n", CB, CN);
    printf("  --photo=XXX\t\tSpecify name of JPEG file (Default: photo.jpg)\n");
    printf("  --config=XXX\t\tOverride config file location\n");
    printf("\n%s************************** LDAP Optional Arguments **************%s\n", CB, CN);
    printf("  --bind-dn=XXX\t\tUsername to bind with\n");
    printf("  --bind-pw=XXX\t\tPassword to bind with\n");
    printf("  --base-dn=XXX\t\tBase DN to search\n");
    printf("  --host=XXX\t\tLDAP Server hostname\n");
    printf("  --port=XXX\t\tTCP Port Server is listening on\n");
    printf("  --attribute=XXX\tSet LDAP Attribute (Default: jpegPhoto)\n");
    printf("  --dn=XXX\t\tDirectly specify the Target DN\n");
    printf("  --filter=XXX\t\tFilter attribute (Default: sAMAccountName)\n");
    printf("  --class=XXX\t\tSpecify objectClass (Default: user)\n\n");
}

int main(int argc, char *argv[]) {
    CMDOPTS CMD = PARSE_ARGS(argc, argv);
    LDAP_DATA DATA = {0};
    char *conf_path = DEFAULT_CONF;
    int RETVAL = SUCCESS;

    // 1. Set Hardcoded Defaults
    DATA.ATTRIBUTE   = copyString("jpegPhoto");
    DATA.PHOTO_NAME  = copyString("photo.jpg");
    DATA.FILTER_ATTR = copyString("sAMAccountName");
    DATA.OBJ_CLASS   = copyString("user");
    DATA.LDAP_VER    = 3; 
    DATA.LDAP_TCP_PORT = 389; 
    DATA.SCOPE       = LDAP_SCOPE_SUBTREE;

    // 2. Check for Config File Override
    for (int i=1; i<=CMD.OPT_COUNT; i++) {
        if (CMD.SWITCH[i] && strcmp(CMD.SWITCH[i], "--config") == 0) conf_path = CMD.SWITCH_ARGS[i];
    }
    // 3. Load Config File
    LOAD_CONFIG(conf_path, &DATA);

    // 4. FULL CLI OVERRIDE LOOP (The logic you wanted back)
    for (int i=1; i<=CMD.OPT_COUNT; i++) {
        if (CMD.SWITCH[i] && CMD.SWITCH_ARGS[i]) {
            char *V = CMD.SWITCH_ARGS[i];
            if (strcmp(CMD.SWITCH[i], "--host") == 0)      { free(DATA.LDAP_HOST); DATA.LDAP_HOST = copyString(V); }
            if (strcmp(CMD.SWITCH[i], "--port") == 0)      DATA.LDAP_TCP_PORT = atoi(V);
            if (strcmp(CMD.SWITCH[i], "--bind-dn") == 0)   { free(DATA.BIND_DN); DATA.BIND_DN = copyString(V); }
            if (strcmp(CMD.SWITCH[i], "--bind-pw") == 0)   { free(DATA.BIND_PW); DATA.BIND_PW = copyString(V); }
            if (strcmp(CMD.SWITCH[i], "--base-dn") == 0)   { free(DATA.BASE_DN); DATA.BASE_DN = copyString(V); }
            if (strcmp(CMD.SWITCH[i], "--name") == 0)      { free(DATA.SEARCHBASE); DATA.SEARCHBASE = copyString(V); }
            if (strcmp(CMD.SWITCH[i], "--photo") == 0)     { free(DATA.PHOTO_NAME); DATA.PHOTO_NAME = copyString(V); }
            if (strcmp(CMD.SWITCH[i], "--attribute") == 0 || strcmp(CMD.SWITCH[i], "--attrib") == 0) 
                                                           { free(DATA.ATTRIBUTE); DATA.ATTRIBUTE = copyString(V); }
            if (strcmp(CMD.SWITCH[i], "--dn") == 0)        { free(DATA.TARGET_DN); DATA.TARGET_DN = copyString(V); }
            if (strcmp(CMD.SWITCH[i], "--filter") == 0)    { free(DATA.FILTER_ATTR); DATA.FILTER_ATTR = copyString(V); }
            if (strcmp(CMD.SWITCH[i], "--class") == 0)     { free(DATA.OBJ_CLASS); DATA.OBJ_CLASS = copyString(V); }
        }
    }

    // Build Search Filter
    if (DATA.SEARCHBASE) {
        char f[1024]; sprintf(f, "(&(objectClass=%s)(%s=%s))", DATA.OBJ_CLASS, DATA.FILTER_ATTR, DATA.SEARCHBASE);
        DATA.FILTER = copyString(f);
    }
    if ( CMD.BOL_HELP) {
        SHOW_HELP(argv[0]);
        return 0;
    }
    if (argc == 1) {
       printf("jpegPhoto v1.6: No options specified.\n");
       printf("Usage: ./jpegPhoto --name=<user> [--get|--post]\n");
       printf("Try './jpegPhoto --help' for more information.\n");
       return 0;
    } else {
        // Step 1: Connect and Find DN
        char *dn_to_use = LDAP_CONNECT_AND_FIND(&DATA, &CMD);

        if (dn_to_use) {
            // Step 2: Route Actions
            boolean IS_GET = FALSE, IS_POST = FALSE;
            for(int i=1; i<=CMD.OPT_COUNT; i++) {
                if (CMD.SWITCH[i]) {
                    if (strcmp(CMD.SWITCH[i], "--get") == 0) IS_GET = TRUE;
                    if (strcmp(CMD.SWITCH[i], "--post") == 0) IS_POST = TRUE;
                    if (strcmp(CMD.SWITCH[i], "--bw") == 0) { CLR=CN; CLG=CN; CY=CN; CB=CN; CLB=CN; }
                }
            }

            if (IS_GET)  GET_PHOTO(&DATA, &CMD, dn_to_use);
            if (IS_POST) POST_PHOTO(&DATA, &CMD, dn_to_use);

            // Cleanup DN
            if (DATA.TARGET_DN && strcmp(dn_to_use, DATA.TARGET_DN) == 0) free(dn_to_use);
            else ldap_memfree(dn_to_use);
        }
        
        if (DATA.IO) ldap_unbind(DATA.IO);
    }

    // Cleanup and free strings
    if (DATA.LDAP_HOST)  free(DATA.LDAP_HOST);
    if (DATA.BIND_DN)    free(DATA.BIND_DN);
    if (DATA.BIND_PW)    free(DATA.BIND_PW);
    if (DATA.BASE_DN)    free(DATA.BASE_DN);
    if (DATA.SEARCHBASE) free(DATA.SEARCHBASE);
    if (DATA.FILTER_ATTR) free(DATA.FILTER_ATTR);
    if (DATA.OBJ_CLASS)  free(DATA.OBJ_CLASS);
    if (DATA.FILTER)     free(DATA.FILTER);
    if (DATA.ATTRIBUTE)  free(DATA.ATTRIBUTE);
    if (DATA.PHOTO_NAME) free(DATA.PHOTO_NAME);
    if (DATA.TARGET_DN)  free(DATA.TARGET_DN);

    return RETVAL;
}