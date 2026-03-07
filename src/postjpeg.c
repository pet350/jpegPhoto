#include "jpegPhoto.h"
#include <stdio.h>
#include <sys/stat.h>

int POST_PHOTO(LDAP_DATA *DATA, CMDOPTS *CMD, char *dn) {
    struct stat st;
    if (stat(DATA->PHOTO_NAME, &st) != 0) {
        if (!CMD->BOL_BRIEF) printf("%sFile %s not found.%s\n", CLR, DATA->PHOTO_NAME, CN);
        return FAILURE;
    }

    FILE *f = fopen(DATA->PHOTO_NAME, "rb");
    unsigned char *buf = malloc(st.st_size);
    fread(buf, st.st_size, 1, f); fclose(f);
    
    int w, h, d;
    if (VALIDATE_JPEG(buf, st.st_size, &w, &h, &d)) {
        struct berval photo_bv = { (unsigned long)st.st_size, (char*)buf };
        struct berval *vals[2] = { &photo_bv, NULL };
        LDAPMod mod;
        mod.mod_op = LDAP_MOD_REPLACE | LDAP_MOD_BVALUES;
        mod.mod_type = DATA->ATTRIBUTE;
        mod.mod_vals.modv_bvals = vals;
        LDAPMod *mods[2] = { &mod, NULL };

        if (ldap_modify_s(DATA->IO, dn, mods) == LDAP_SUCCESS) {
            if (!CMD->BOL_BRIEF) printf("%sUploaded %dx%d to %s%s\n", CLG, w, h, dn, CN);
        } else {
            if (!CMD->BOL_BRIEF) printf("%sUpload failed on server.%s\n", CLR, CN);
        }
    }
    free(buf);
    return SUCCESS;
}
