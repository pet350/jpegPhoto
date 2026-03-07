#ifndef JPEGPHOTO_H
#define JPEGPHOTO_H

#define LDAP_DEPRECATED 1
#include <ldap.h>
#include <string.h>
#include <stdlib.h>
#include <wand/MagickWand.h>

/* Global Definitions */
#define TRUE  1
#define FALSE 0
#define SUCCESS 0
#define FAILURE 1

/* Color Codes for Terminal Output */
#define CN  "\x1B[0m"   /* Reset */
#define CLR "\x1B[31m"  /* Red   */
#define CLG "\x1B[32m"  /* Green */
#define CLY "\x1B[33m"  /* Yellow*/
#define CLB "\x1B[34m"  /* Blue  */
#define CLP "\x1B[35m"  /* Purple*/
#define CY  "\x1B[36m"  /* Cyan  */
#define CB  "\x1B[1m"   /* Bold  */

/* Command Line Options Structure */
typedef struct {
    int  BOL_HELP;
    int  BOL_VERBOSE;
    int  BOL_BRIEF;
    int  BOL_BW;
    int  BOL_GET;
    int  BOL_POST;
    int  BOL_OPTIMIZE;
    int  BOL_EXPORT;
    int  BOL_IMPORT;
    int  TARGET_W;
    int  TARGET_H;
    char *USER_NAME;
    char *PHOTO_FILE;
    char *CONFIG_FILE;
} CMDOPTS;

/* LDAP Data Structure */
typedef struct {
    char *LDAP_HOST;
    int   LDAP_TCP_PORT;
    char *BIND_DN;
    char *BIND_PW;
    char *BASE_DN;
    char *FILTER;
    char *ATTRIBUTE;
    char *TARGET_DN;
    char *PHOTO_NAME;
    int   LDAP_VER;
    int   SCOPE;
    LDAP  *IO;
    LDAPMessage *ANSWER;
} LDAP_DATA;

/* Function Prototypes */
char* copyString(const char *s);
char* trim(char* s);
void  LOAD_CONFIG(const char *filename, LDAP_DATA *DATA);
int   VALIDATE_JPEG(unsigned char *data, size_t size, int *w, int *h, int *d);
char* LDAP_CONNECT_AND_FIND(LDAP_DATA *DATA, CMDOPTS *CMD);
int   GET_PHOTO(LDAP_DATA *DATA, CMDOPTS *CMD, char *dn);
int   POST_PHOTO(LDAP_DATA *DATA, CMDOPTS *CMD, char *dn);
unsigned char* PROCESS_IMAGE(unsigned char* input_data, size_t input_size, CMDOPTS *CMD, size_t *output_size);
int EXPORT_ALL_PHOTOS(LDAP_DATA *DATA, CMDOPTS *CMD);
int IMPORT_ALL_PHOTOS(LDAP_DATA *DATA, CMDOPTS *CMD);

#endif
