#include "jpegPhoto.h"
#include <stdio.h>
#include <stdlib.h> // For free()

int GET_PHOTO(LDAP_DATA *DATA, CMDOPTS *CMD, char *dn) {
    char *attrs[] = { DATA->ATTRIBUTE, NULL };
    LDAPMessage *res;
    char final_filename[256];

    // --- Logic to determine filename from DN ---
    char **parts = ldap_explode_dn(dn, 1); // 1 = remove "CN="
    if (parts && parts[0]) {
        snprintf(final_filename, sizeof(final_filename), "%s.jpg", parts[0]);
        ldap_value_free(parts);
    } else {
        // Fallback to the default if DN parsing fails
        // strncpy(final_filename, DATA->PHOTO_NAME, sizeof(final_filename));
	// Force a null terminator at the very end and copy 1 byte less than total size
	memset(final_filename, 0, sizeof(final_filename));
	strncpy(final_filename, DATA->PHOTO_NAME, sizeof(final_filename) - 1);
    }

    if (ldap_search_s(DATA->IO, dn, LDAP_SCOPE_BASE, "(objectClass=*)", attrs, 0, &res) != LDAP_SUCCESS)
        return FAILURE;

    LDAPMessage *entry = ldap_first_entry(DATA->IO, res);
    struct berval **vals = ldap_get_values_len(DATA->IO, entry, DATA->ATTRIBUTE);

    if (vals) {
        int w, h, d;
        if (VALIDATE_JPEG((unsigned char*)vals[0]->bv_val, vals[0]->bv_len, &w, &h, &d)) {
            FILE *f = fopen(final_filename, "wb"); // Use the dynamically created name
            if (f) { 
                fwrite(vals[0]->bv_val, vals[0]->bv_len, 1, f);
                fclose(f);
                if (!CMD->BOL_BRIEF)
                    printf("%sSaved: %s (%dx%d)%s\n", CLG, final_filename, w, h, CN);
            }
        }
        ldap_value_free_len(vals);
    }
    ldap_msgfree(res);
    return SUCCESS;
}