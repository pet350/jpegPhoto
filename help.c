#include "help.h"
#include <stdio.h>

void SHOW_HELP() {
    printf("\n%sjpegPhoto Tool v1.7 - GigaWare Lan Edition%s\n", CLB, CN);
    printf("Usage: ./jpegPhoto [options]\n\n");

    printf("%sCORE OPERATIONS:%s\n", CLY, CN);
    printf("  --import\t\tExecute batch import from current directory\n");
    printf("  --export\t\tExecute batch export to current directory\n");
    printf("  --post\t\tUpload a single photo to a specific user\n");
    printf("  --get\t\t\tRetrieve and display photo metadata for a user\n");
    printf("  --delete\t\tRemove photo attributes from a user\n\n");

    printf("%sIMAGE PROCESSING:%s\n", CLY, CN);
    printf("  --optimize\t\tCompress JPEG to 75%% quality (Recommended for AD)\n");
    printf("  --resize <W>x<H>\tResize image to specific dimensions (e.g., 120x120)\n\n");

    printf("%sLDAP & ACTIVE DIRECTORY:%s\n", CLY, CN);
    printf("  --name <cn>\t\tCommon Name or sAMAccountName of the target user\n");
    printf("  --photo <file>\tPath to the JPEG file for --post\n");
    printf("  --verbose\t\tShow detailed attribute data and replication info\n");
    printf("  --brief\t\tSuppresses non-essential output\n\n");

    printf("%sTECHNICAL NOTES:%s\n", CLY, CN);
    printf("  * v1.7 now performs dual-writes to both 'jpegPhoto' and 'thumbnailPhoto'.\n");
    printf("  * 'thumbnailPhoto' is automatically indexed for the Global Catalog.\n");
    //printf("  * Optimized for RODC environments (rodc.gigaware.lan).\n\n");
}
