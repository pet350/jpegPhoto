#include "jpegPhoto.h"
#include <ldap.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dirent.h>

char* copyString(const char *s) {
    if (!s) return NULL;
    char *res = malloc(strlen(s) + 1);
    if (res) strcpy(res, s);
    return res;
}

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
    // 1. Only print the big header if we aren't in the middle of a batch import/export
    if (CMD->BOL_VERBOSE && !CMD->BOL_BRIEF && !CMD->BOL_IMPORT && !CMD->BOL_EXPORT) {
        printf("\n%s[ LDAP Session Initialization ]%s\n", CY, CN);
        printf("  Host:       %s:%d\n", DATA->LDAP_HOST, DATA->LDAP_TCP_PORT);
        printf("  Bind DN:    %s\n", DATA->BIND_DN);
        printf("  Base DN:    %s\n", DATA->BASE_DN);
        printf("---------------------------------------------\n");
    }

    char uri[256];
    snprintf(uri, sizeof(uri), "ldap://%s:%d", DATA->LDAP_HOST, DATA->LDAP_TCP_PORT);
    if (ldap_initialize(&DATA->IO, uri) != LDAP_SUCCESS) {
       fprintf(stderr, "Could not initialize LDAP URI: %s\n", uri);
       return NULL;
    }

    ldap_set_option(DATA->IO, LDAP_OPT_PROTOCOL_VERSION, &DATA->LDAP_VER);

    if (ldap_simple_bind_s(DATA->IO, DATA->BIND_DN, DATA->BIND_PW) != LDAP_SUCCESS) {
        if (!CMD->BOL_BRIEF) fprintf(stderr, "%sBind Failed.%s\n", CLR, CN);
        return NULL;
    }

    // If we are given a direct DN via --dn, skip the search logic
    if (DATA->TARGET_DN) return copyString(DATA->TARGET_DN);

    // 2. DYNAMIC FILTER BUILDING
    // We use a local buffer so it's fresh for every --import iteration
    char dynamic_filter[512];
    char *current_filter = NULL;

    if (CMD->USER_NAME) {
        snprintf(dynamic_filter, sizeof(dynamic_filter), "(&(objectClass=user)(|(sAMAccountName=%s)(cn=%s)))", 
                 CMD->USER_NAME, CMD->USER_NAME);
        current_filter = dynamic_filter;
    } else {
        current_filter = DATA->FILTER; // Fallback to config filter if no name
    }

    if (!current_filter) return NULL;

    if (CMD->BOL_VERBOSE && !CMD->BOL_BRIEF) {
        printf("%sQuerying: %s%s\n", CLG, current_filter, CN);
    }

    if (ldap_search_s(DATA->IO, DATA->BASE_DN, DATA->SCOPE, current_filter, NULL, 0, &DATA->ANSWER) == LDAP_SUCCESS) {
        LDAPMessage *entry = ldap_first_entry(DATA->IO, DATA->ANSWER);
        if (entry) {
            if (CMD->BOL_VERBOSE) {
                BerElement *ber;
                char *attr = ldap_first_attribute(DATA->IO, entry, &ber);
                while (attr != NULL) {
                    struct berval **vals = ldap_get_values_len(DATA->IO, entry, attr);
                    if (vals) {
                        if (strcmp(attr, DATA->ATTRIBUTE) == 0 ||
                            strcmp(attr, "objectGUID") == 0 ||
                            strcmp(attr, "objectSid") == 0) {
                            printf("  %s%s%s: [Binary Data - %d bytes]\n", CLP, attr, CN, (int)vals[0]->bv_len);
                        } else {
                            printf("  %s%s%s: %s\n", CLP, attr, CN, vals[0]->bv_val);
                        }
                        ldap_value_free_len(vals);
                    }
                    ldap_memfree(attr);
                    attr = ldap_next_attribute(DATA->IO, entry, ber);
                }
                if (ber) ber_free(ber, 0);
            }
            return ldap_get_dn(DATA->IO, entry);
        }
    }

    return NULL;
}


int EXPORT_ALL_PHOTOS(LDAP_DATA *DATA, CMDOPTS *CMD) {
    LDAPMessage *res, *entry;
    // Filter: only users that have a jpegPhoto set
    char *filter = "(&(objectClass=user)(jpegPhoto=*))";

    if (CMD->BOL_VERBOSE) printf("%sSearching for all users with photos...%s\n", CY, CN);

    if (ldap_search_s(DATA->IO, DATA->BASE_DN, LDAP_SCOPE_SUBTREE, filter, NULL, 0, &res) != LDAP_SUCCESS) {
        fprintf(stderr, "Export search failed.\n");
        return FAILURE;
    }

    int count = ldap_count_entries(DATA->IO, res);
    if (count == 0) {
        printf("No photos found to export.\n");
        ldap_msgfree(res);
        return SUCCESS;
    }

    printf("%sFound %d users. Starting batch export...%s\n", CLG, count, CN);

    for (entry = ldap_first_entry(DATA->IO, res); entry != NULL; entry = ldap_next_entry(DATA->IO, entry)) {
        char *dn = ldap_get_dn(DATA->IO, entry);
        if (dn) {
            // Re-use your existing logic to download and save
            GET_PHOTO(DATA, CMD, dn);
            ldap_memfree(dn);
        }
    }

    ldap_msgfree(res);
    return SUCCESS;
}

int IMPORT_ALL_PHOTOS(LDAP_DATA *DATA, CMDOPTS *CMD) {
    struct dirent *de;
    DIR *dr = opendir("."); // Scan current directory
    if (dr == NULL) {
        printf("Could not open current directory\n");
        return FAILURE;
    }

    printf("%sStarting Batch Import...%s\n", CLG, CN);

    while ((de = readdir(dr)) != NULL) {
        // Only process .jpg files
        if (strstr(de->d_name, ".jpg") || strstr(de->d_name, ".jpeg")) {
            char name_buffer[256];
            strncpy(name_buffer, de->d_name, sizeof(name_buffer));

            // Strip the extension to get the LDAP Name (e.g., "Chris Perry.jpg" -> "Chris Perry")
            char *ext = strrchr(name_buffer, '.');
            if (ext) *ext = '\0';

            if (CMD->BOL_VERBOSE) printf("\n%s[Importing: %s]%s\n", CY, name_buffer, CN);

            // Temporarily override CMD structure for this specific file
            CMD->USER_NAME = name_buffer;
            CMD->PHOTO_FILE = de->d_name;

            // Find the DN for this name (using your robust filter)
            char *dn = LDAP_CONNECT_AND_FIND(DATA, CMD);
            if (dn) {
                POST_PHOTO(DATA, CMD, dn);
                free(dn);
            } else {
                printf("%s[!] Skip: No LDAP match for '%s'%s\n", CLR, name_buffer, CN);
            }
        }
    }
    closedir(dr);
    return SUCCESS;
}
