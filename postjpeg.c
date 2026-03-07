#include "jpegPhoto.h"
#include <stdio.h>
#include <stdlib.h>

unsigned char* PROCESS_IMAGE(unsigned char* input_data, size_t input_size, CMDOPTS *CMD, size_t *output_size) {
    MagickWand *wand = NULL;
    unsigned char *blob = NULL;

    MagickWandGenesis();
    wand = NewMagickWand();

    if (MagickReadImageBlob(wand, input_data, input_size) == MagickFalse) {
        fprintf(stderr, "%sError: Could not decode JPEG file.%s\n", CLR, CN);
        return NULL;
    }

    if (CMD->TARGET_W > 0 && CMD->TARGET_H > 0) {
        if (CMD->BOL_VERBOSE) printf("  [Image] Resizing to %dx%d...\n", CMD->TARGET_W, CMD->TARGET_H);
        MagickResizeImage(wand, CMD->TARGET_W, CMD->TARGET_H, LanczosFilter, 1);
    }

    if (CMD->BOL_OPTIMIZE) {
        if (CMD->BOL_VERBOSE) printf("  [Image] Optimizing JPEG compression (75%%)...\n");
        MagickSetImageCompressionQuality(wand, 75);
    }

    blob = MagickGetImageBlob(wand, output_size);

    DestroyMagickWand(wand);
    MagickWandTerminus();

    return blob; 
}

int POST_PHOTO(LDAP_DATA *DATA, CMDOPTS *CMD, char *dn) {
    FILE *f = fopen(CMD->PHOTO_FILE, "rb");
    if (!f) {
        fprintf(stderr, "Cannot open %s for reading.\n", CMD->PHOTO_FILE);
        return FAILURE;
    }

    fseek(f, 0, SEEK_END);
    size_t size = ftell(f);
    fseek(f, 0, SEEK_SET);
    unsigned char *data = malloc(size);

    if (fread(data, 1, size, f) != size) {
        fprintf(stderr, "%sError: Could not read full file data.%s\n", CLR, CN);
        free(data);
        fclose(f);
        return FAILURE;
    }
    fclose(f);

    unsigned char *final_data = data;
    size_t final_size = size;
    unsigned char *processed_blob = NULL;

    if (CMD->TARGET_W > 0 || CMD->BOL_OPTIMIZE) {
        processed_blob = PROCESS_IMAGE(data, size, CMD, &final_size);
        if (processed_blob) {
            final_data = processed_blob;
            if (!CMD->BOL_BRIEF) printf("%sImage processed: %ld bytes%s\n", CLG, final_size, CN);
        }
    }

    // --- DUAL ATTRIBUTE UPDATE LOGIC ---
    struct berval val;
    val.bv_val = (char *)final_data;
    val.bv_len = final_size;
    struct berval *vals[2] = { &val, NULL };

    // We define two mods: one for jpegPhoto and one for thumbnailPhoto
    LDAPMod mod_jpeg;
    mod_jpeg.mod_op = LDAP_MOD_REPLACE | LDAP_MOD_BVALUES;
    mod_jpeg.mod_type = "jpegPhoto";
    mod_jpeg.mod_bvalues = vals;

    LDAPMod mod_thumb;
    mod_thumb.mod_op = LDAP_MOD_REPLACE | LDAP_MOD_BVALUES;
    mod_thumb.mod_type = "thumbnailPhoto";
    mod_thumb.mod_bvalues = vals;

    // The mods array must be NULL terminated and now has 2 real entries
    LDAPMod *mods[3];
    mods[0] = &mod_jpeg;
    mods[1] = &mod_thumb;
    mods[2] = NULL;

    if (ldap_modify_s(DATA->IO, dn, mods) == LDAP_SUCCESS) {
        if (!CMD->BOL_BRIEF) {
            printf("%sSuccessfully updated jpegPhoto & thumbnailPhoto for %s%s\n", CLG, dn, CN);
        }
    } else {
        // If the dual update fails, it might be because the schema is weird, 
        // but for AD on rodc.gigaware.lan, this is standard.
        fprintf(stderr, "%sFailed to update LDAP attributes.%s\n", CLR, CN);
    }

    if (processed_blob) MagickRelinquishMemory(processed_blob);
    free(data);
    return SUCCESS;
}
