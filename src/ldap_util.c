#include "jpegPhoto.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

char* trim(char* s) {
    char* end;
    while(isspace((unsigned char)*s)) s++;
    if(*s == 0) return s;
    end = s + strlen(s) - 1;
    while(end > s && isspace((unsigned char)*end)) end--;
    end[1] = '\0';
    return s;
}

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

void LOAD_CONFIG(const char *filename, LDAP_DATA *DATA) {
    FILE *fp = fopen(filename, "r");
    if (!fp) return;
    char line[4096];
    while (fgets(line, sizeof(line), fp)) {
        line[strcspn(line, "\r\n")] = 0;
        char *ptr = trim(line);
        if (ptr[0] == '#' || ptr[0] == '\0') continue;
        char *eq = strchr(ptr, '=');
        if (eq) {
            *eq = '\0'; 
            char *k = trim(ptr), *v = trim(eq + 1); 
            if (strcmp(k, "HOST") == 0)      DATA->LDAP_HOST = copyString(v);
            if (strcmp(k, "BIND_DN") == 0)   DATA->BIND_DN = copyString(v);
            if (strcmp(k, "BIND_PW") == 0)   DATA->BIND_PW = copyString(v);
            if (strcmp(k, "BASE_DN") == 0)   DATA->BASE_DN = copyString(v);
            if (strcmp(k, "ATTRIBUTE") == 0) DATA->ATTRIBUTE = copyString(v);
            if (strcmp(k, "PORT") == 0)      DATA->LDAP_TCP_PORT = atoi(v);
        }
    }
    fclose(fp);
}

char* LDAP_CONNECT_AND_FIND(LDAP_DATA *DATA, CMDOPTS *CMD) {
    if (CMD->BOL_VERBOSE && !CMD->BOL_BRIEF) {
        printf("\n%s[ LDAP Session Initialization ]%s\n", CY, CN);
        printf("  Host:       %s:%d\n", DATA->LDAP_HOST, DATA->LDAP_TCP_PORT);
        printf("  Bind DN:    %s\n", DATA->BIND_DN);
        printf("  Base DN:    %s\n", DATA->BASE_DN);
        if (DATA->FILTER) printf("  Filter:     %s\n", DATA->FILTER);
        printf("---------------------------------------------\n");
    }

    DATA->IO = ldap_init(DATA->LDAP_HOST, DATA->LDAP_TCP_PORT);
    ldap_set_option(DATA->IO, LDAP_OPT_PROTOCOL_VERSION, &DATA->LDAP_VER);
    
    if (ldap_simple_bind_s(DATA->IO, DATA->BIND_DN, DATA->BIND_PW) != LDAP_SUCCESS) {
        if (!CMD->BOL_BRIEF) fprintf(stderr, "%sBind Failed.%s\n", CLR, CN);
        return NULL;
    }

    if (CMD->BOL_VERBOSE && !CMD->BOL_BRIEF) printf("%sBind successful. Querying directory...%s\n", CLG, CN);

    if (DATA->TARGET_DN) return copyString(DATA->TARGET_DN);

if (DATA->FILTER) {
        if (ldap_search_s(DATA->IO, DATA->BASE_DN, DATA->SCOPE, DATA->FILTER, NULL, 0, &DATA->ANSWER) == LDAP_SUCCESS) {
            LDAPMessage *entry = ldap_first_entry(DATA->IO, DATA->ANSWER);
            if (entry) {
                if (CMD->BOL_VERBOSE) {
                    BerElement *ber;
                    char *attr = ldap_first_attribute(DATA->IO, entry, &ber);
                    while (attr != NULL) {
                        struct berval **vals = ldap_get_values_len(DATA->IO, entry, attr);
                        if (vals) {
                            if (strcmp(attr, DATA->ATTRIBUTE) == 0) {
                                printf("  %s%s%s: [Binary Data - %d bytes]\n", CLP, attr, CN, (int)vals[0]->bv_len);
                            } else {
                                printf("  %s%s%s: %s\n", CLP, attr, CN, vals[0]->bv_val);
                            }
                            ldap_value_free_len(vals);
                        } // <--- This was the missing one!
                        ldap_memfree(attr); // Added this to prevent memory leaks
                        attr = ldap_next_attribute(DATA->IO, entry, ber);
                    }
                    if (ber) ber_free(ber, 0);
                }
                return ldap_get_dn(DATA->IO, entry);
            }
        }
    }
    return NULL;
}
