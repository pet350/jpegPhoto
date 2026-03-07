#ifndef JPEGPHOTO_H
#define JPEGPHOTO_H

#define LDAP_DEPRECATED 1

/* 1. System Headers First */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ldap.h>
#include <sys/stat.h>

/* 2. Project Headers Second */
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
    char *FILTER_ATTR;
    char *OBJ_CLASS;
    char *FILTER;
    char *ATTRIBUTE;
    char *PHOTO_NAME;
    char *TARGET_DN;
    LDAPMessage *ANSWER;
} LDAP_DATA;

// Function Prototypes
char* trim(char* s);
int VALIDATE_JPEG(unsigned char *data, size_t size, int *w, int *h, int *d);
void LOAD_CONFIG(const char *filename, LDAP_DATA *DATA);
char* LDAP_CONNECT_AND_FIND(LDAP_DATA *DATA, CMDOPTS *CMD);
int GET_PHOTO(LDAP_DATA *DATA, CMDOPTS *CMD, char *dn);
int POST_PHOTO(LDAP_DATA *DATA, CMDOPTS *CMD, char *dn);

#endif