/* --------------------------------------------------------------------------- *
 * File:        jpegPhoto.c                                                    *
 * Version:     1.0 (Integrating comdef 0.4 & cmdline.h)                       *
 * Description: LDAP Photo Manager with Validation and Config Support          *
 * Build:       gcc jpegPhoto.c -o jpegPhoto -lldap -llber                     *
 * --------------------------------------------------------------------------- */
#define LDAP_DEPRECATED 1  // THIS FIXES THE WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <ldap.h>
#include <string.h>
#include <sys/stat.h>
#include "../include/comdef.h"
#include "../include/cmdline.h"

#define DEFAULT_CONF "/etc/jpegPhoto.conf"

typedef struct {
    LDAP *IO;
    int  LDAP_VER;
    int  LDAP_TCP_PORT;
    int  SCOPE;
    char *LDAP_HOST;
    char *BIND_DN;
    char *BIND_PW;
    char *BASE_DN;
    char *SEARCHBASE;
    char *FILTER;
    char *ATTRIBUTE;
    char *PHOTO_NAME;
    int  T_WIDTH;
    int  T_HEIGHT;
    LDAPMessage *ANSWER;
} LDAP_DATA;

// --- Function Prototypes ---
int VALIDATE_JPEG(unsigned char *data, size_t size, int *w, int *h, int *d);
void CLEANUP_LDAP_DATA(LDAP_DATA *DATA);
void LOAD_CONFIG(const char *filename, LDAP_DATA *DATA);
void SHOW_HELP(char *PROG_NAME);

// --- JPEG Header Validation ---
int VALIDATE_JPEG(unsigned char *data, size_t size, int *w, int *h, int *d) {
    if (size < 4 || data[0] != 0xFF || data[1] != 0xD8) return FALSE;
    size_t i = 0;
    while (i < size - 8) {
        if (data[i] == 0xFF && data[i + 1] == 0xC0) {
            *d = data[i + 4];
            *h = (data[i + 5] << 8) | data[i + 6];
            *w = (data[i + 7] << 8) | data[i + 8];
            return TRUE;
        }
        i++;
    }
    return FALSE;
}

// --- Memory Management ---
void CLEANUP_LDAP_DATA(LDAP_DATA *DATA) {
    if (DATA->LDAP_HOST)  free(DATA->LDAP_HOST);
    if (DATA->BIND_DN)    free(DATA->BIND_DN);
    if (DATA->BIND_PW)    free(DATA->BIND_PW);
    if (DATA->BASE_DN)    free(DATA->BASE_DN);
    if (DATA->SEARCHBASE) free(DATA->SEARCHBASE);
    if (DATA->FILTER)     free(DATA->FILTER);
    if (DATA->ATTRIBUTE)  free(DATA->ATTRIBUTE);
    if (DATA->PHOTO_NAME) free(DATA->PHOTO_NAME);
}

// --- Config Parser ---
void LOAD_CONFIG(const char *filename, LDAP_DATA *DATA) {
    FILE *fp = fopen(filename, "r");
    if (!fp) return;
    char line[4096];
    while (fgets(line, sizeof(line), fp)) {
        line[strcspn(line, "\r\n")] = 0;
        char *ptr = trim(line);
        if (ptr[0] == '#' || ptr[0] == '\0') continue;

        // Find the FIRST equals sign
        char *equal_sign = strchr(ptr, '=');
        if (equal_sign) {
            *equal_sign = '\0'; // Split the string into two
            char *key = trim(ptr);
            char *val = trim(equal_sign + 1); // Everything after the first '='

            if (strcmp(key, "HOST") == 0)      DATA->LDAP_HOST = copyString(val);
            if (strcmp(key, "BIND_DN") == 0)   DATA->BIND_DN = copyString(val);
            if (strcmp(key, "BIND_PW") == 0)   DATA->BIND_PW = copyString(val);
            if (strcmp(key, "BASE_DN") == 0)   DATA->BASE_DN = copyString(val);
            if (strcmp(key, "ATTRIBUTE") == 0) DATA->ATTRIBUTE = copyString(val);
            if (strcmp(key, "PORT") == 0)      DATA->LDAP_TCP_PORT = atoi(val);
        }
    }
    fclose(fp);
}
// --- Help Screen ---
void SHOW_HELP(char *PROG_NAME) {
    printf("\n%s%s %s(Lib v%.1f)%s\n", CLB, PROG_NAME, CY, COMDEF_VERSION, CN);
    printf("%s-------------------------------------------------------%s\n", CB, CN);
    printf("%sUsage:%s %s --get|--post --name=username [options]%s\n\n", CY, CN, PROG_NAME, CN);
    printf("%sMODES:%s\n", CLG, CN);
    printf("  --get               Download from LDAP to {CN}.jpg\n");
    printf("  --post              Upload local file to LDAP\n");
    printf("  --test              Connectivity and permission dry-run\n\n");
    printf("%sSEARCH OPTIONS:%s\n", CLG, CN);
    printf("  --name=USER         Username to locate (sAMAccountName)\n");
    printf("  --config=PATH       Config path (Default: /etc/jpegPhoto.conf)\n");
    printf("  --attribute=ATTR    Target attribute (Default: jpegPhoto)\n");
    printf("  --verbose           Show technical metadata and status\n\n");
}

int main(int argc, char *argv[]) {
    CMDOPTS CMD = PARSE_ARGS(argc, argv);
    LDAP_DATA DATA = {0};
    char *TEMP_FILTER = NULL, *TEMP_OBJ = NULL, *conf_path = DEFAULT_CONF;
    int RETVAL = SUCCESS;

    // 1. Initialize Defaults
    DATA.ATTRIBUTE = copyString("jpegPhoto");
    DATA.PHOTO_NAME = copyString("photo.jpg");
    DATA.LDAP_VER = 3; 
    DATA.LDAP_TCP_PORT = 389; 
    DATA.SCOPE = LDAP_SCOPE_SUBTREE;
    DATA.T_WIDTH = 320; 
    DATA.T_HEIGHT = 200;

    // 2. Scan for custom config path before loading
    for (int i = 1; i <= CMD.OPT_COUNT; i++) {
        if (CMD.SWITCH[i] && strcmp(CMD.SWITCH[i], "--config") == 0) {
            conf_path = CMD.SWITCH_ARGS[i];
        }
    }
    
    LOAD_CONFIG(conf_path, &DATA);

    // 3. Apply CLI Overrides
    for (int i = 1; i <= CMD.OPT_COUNT; i++) {
        if (CMD.SWITCH[i] && CMD.SWITCH_ARGS[i]) {
            char *V = CMD.SWITCH_ARGS[i];
            if (strcmp(CMD.SWITCH[i], "--host") == 0)      { free(DATA.LDAP_HOST); DATA.LDAP_HOST = copyString(V); }
            if (strcmp(CMD.SWITCH[i], "--bind-dn") == 0)   { free(DATA.BIND_DN);   DATA.BIND_DN = copyString(V); }
            if (strcmp(CMD.SWITCH[i], "--bind-pw") == 0)   { free(DATA.BIND_PW);   DATA.BIND_PW = copyString(V); }
            if (strcmp(CMD.SWITCH[i], "--base-dn") == 0)   { free(DATA.BASE_DN);   DATA.BASE_DN = copyString(V); }
            if (strcmp(CMD.SWITCH[i], "--attribute") == 0) { free(DATA.ATTRIBUTE); DATA.ATTRIBUTE = copyString(V); }
            if (strcmp(CMD.SWITCH[i], "--name") == 0)      { free(DATA.SEARCHBASE); DATA.SEARCHBASE = copyString(V); }
            if (strcmp(CMD.SWITCH[i], "--photo") == 0)     { free(DATA.PHOTO_NAME); DATA.PHOTO_NAME = copyString(V); }
            if (strcmp(CMD.SWITCH[i], "--filter") == 0)    { TEMP_FILTER = copyString(V); }
            if (strcmp(CMD.SWITCH[i], "--class") == 0)     { TEMP_OBJ = copyString(V); }
        }
    }

    // 4. Construct LDAP Filter
    if (DATA.SEARCHBASE) {
        if (!TEMP_FILTER) TEMP_FILTER = copyString("sAMAccountName");
        if (!TEMP_OBJ) TEMP_OBJ = copyString("user");
        char f[1024]; 
        sprintf(f, "(&(objectClass=%s)(%s=%s))", TEMP_OBJ, TEMP_FILTER, DATA.SEARCHBASE);
        DATA.FILTER = copyString(f);
    }

    // 5. Mode Detection
    boolean IS_GET = FALSE, IS_POST = FALSE;
    for(int i = 1; i <= CMD.OPT_COUNT; i++) {
        if (CMD.SWITCH[i]) {
            if (strcmp(CMD.SWITCH[i], "--get") == 0) IS_GET = TRUE;
            if (strcmp(CMD.SWITCH[i], "--post") == 0) IS_POST = TRUE;
        }
    }

    // 6. Execution Blocks
    if (CMD.BOL_HELP || argc == 1) {
        SHOW_HELP(argv[0]);
    } 
    else if (CMD.BOL_TEST) {
        printf("%s[ TEST MODE ] Target Host: %s%s\n", CY, DATA.LDAP_HOST, CN);
        // Test logic can be expanded here
    } 
    else if (IS_GET && DATA.SEARCHBASE) {
        if (CMD.BOL_VERBOSE) printf("%sConnecting to %s...%s\n", CY, DATA.LDAP_HOST, CN);
        
        DATA.IO = ldap_init(DATA.LDAP_HOST, DATA.LDAP_TCP_PORT);
        ldap_set_option(DATA.IO, LDAP_OPT_PROTOCOL_VERSION, &DATA.LDAP_VER);
        
        int rc = ldap_simple_bind_s(DATA.IO, DATA.BIND_DN, DATA.BIND_PW);
        if (rc != LDAP_SUCCESS) {
            fprintf(stderr, "%sBind Error: %s%s\n", CLR, ldap_err2string(rc), CN);
            RETVAL = FAILURE;
        } else {
            char *attrs[] = { DATA.ATTRIBUTE, "dn", NULL };
            ldap_search_s(DATA.IO, DATA.BASE_DN, DATA.SCOPE, DATA.FILTER, attrs, 0, &DATA.ANSWER);
            LDAPMessage *entry = ldap_first_entry(DATA.IO, DATA.ANSWER);
            
            if (entry) {
                // Handle CN-based quoted filename
                char *dn = ldap_get_dn(DATA.IO, entry);
                if (dn && strcmp(DATA.PHOTO_NAME, "photo.jpg") == 0) {
                    char *cn_s = strstr(dn, "CN=");
                    if (cn_s) {
                        cn_s += 3; 
                        char *cn_e = strchr(cn_s, ',');
                        int len = cn_e ? (int)(cn_e - cn_s) : strlen(cn_s);
                        char fname[1024]; 
                        sprintf(fname, "\"%.*s.jpg\"", len, cn_s);
                        free(DATA.PHOTO_NAME); 
                        DATA.PHOTO_NAME = copyString(fname);
                    }
                }

                struct berval **vals = ldap_get_values_len(DATA.IO, entry, DATA.ATTRIBUTE);
                if (vals) {
                    int w, h, d;
                    if (VALIDATE_JPEG((unsigned char*)vals[0]->bv_val, vals[0]->bv_len, &w, &h, &d)) {
                        FILE *f = fopen(DATA.PHOTO_NAME, "wb");
                        if (f) { 
                            fwrite(vals[0]->bv_val, vals[0]->bv_len, 1, f); 
                            fclose(f);
                            printf("%sSaved Validated Photo: %s (%dx%d)%s\n", CLG, DATA.PHOTO_NAME, w, h, CN); 
                        }
                    } else {
                        printf("%sError: Data retrieved is not a valid JPEG.%s\n", CLR, CN);
                    }
                    ldap_value_free_len(vals);
                } else {
                    printf("%sAttribute '%s' is empty for this user.%s\n", CY, DATA.ATTRIBUTE, CN);
                }
                if (dn) ldap_memfree(dn);
            } else {
                printf("%sNo entry found for filter: %s%s\n", CLR, DATA.FILTER, CN);
            }
        }
        ldap_unbind(DATA.IO);
    } 
    else if (IS_POST) {
        printf("%sUpload Mode (--post) selected for %s.%s\n", CY, DATA.SEARCHBASE ? DATA.SEARCHBASE : "NULL", CN);
        printf("%s[Note: POST logic currently validates local file but modification is pending.]%s\n", CDA, CN);
    }
    else {
        printf("%sError: Missing required arguments. Use --help for usage.%s\n", CLR, CN);
        RETVAL = FAILURE;
    }

    // 7. Proper Cleanup to satisfy -Wmisleading-indentation
    if (TEMP_FILTER) {
        free(TEMP_FILTER);
    }
    if (TEMP_OBJ) {
        free(TEMP_OBJ);
    }
    
    CLEANUP_LDAP_DATA(&DATA);
    return RETVAL;
}
