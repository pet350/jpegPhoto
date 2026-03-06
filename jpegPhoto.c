/* --------------------------------------------------------------------------- *
 * File:        jpegPhoto.c                                                    *
 * Author:      Peter Talbott					               *
 *									       *
 * This Program is intended to get and post jpegPhotos in LDAP Directory       *
 *									       *
 * Must be built with -lldap  -DLDAP_DEPRECATED 			       *
 * Ex:     gcc jpegPhoto.c -o jpegPhoto -lldap  -DLDAP_DEPRECATED              *
 * --------------------------------------------------------------------------- */

#include <stdio.h>
#include <stdlib.h>
#include <ldap.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include "../include/comdef.h"
#include "../include/cmdline.h"

#ifndef MAX_STRING
    #define MAX_STRING 512
#endif

// Define some Constant Variables
const float VERSION=0.3;
const char *AUTHOR="Peter Talbott";
const char *DATED="03/14/2024, 11/01/2025, 11/02/2025";

// Define string array with Help contents
const char *HELP_CMDLINE[]={ 	"This program provides an easy way to manages .JPG files stored in LDAP Directory\n", "\n", "************************** Required Switches ***************************\n", "--get\t\t\tGet JPEG Data from LDAP and save it to disk\n", 
				"--post\t\t\tPost JPEG Data to LDAP from a file\n", "--name=XXX\t\tUsername of the LDAP Account were managing\n\n", "************************** Boolean Switches ****************************\n",  
				"--help\t\t\tDisplay this help message\n", "--verbose\t\tEnable Verbose output\n", "--brief\t\t\tDisplay minimal text to screen\n", "--color\t\t\tEnable colorized text\t\t(Default)\n", 
                                "--bw\t\t\tDo not colorize text\n", "--uniform\t\tPrint rows with uniform colors\n", "\n", "************************** Optional Arguments **************************\n", 
				"--photo=XXX\t\tSpecify name of JPEG file (Default: photo.jpg)\n", "\n", "************************** LDAP Optional Arguments **********************\n", "--bind-dn=XXX\t\tUsername to bind with\n",
				"--bind-pw=XXX\t\tPassword to bind with\n", "--base-dn=XXX\t\tBase DN to search\n", "--host=XXX\t\tLDAP Server hostname\n", "--port=XXX\t\tTCP Port Server is listening on\n", 
				"--attribute=XXX\t\tSet LDAP Attribute (Default: jpegPhoto)\n", "--attrib=XXX\t\tSame as above (--attribute=XXX)\n", "--dn=XXX\t\tSpecify the DN we're working with\n",
				"--filter=XXX\t\tSpecify search filter\n\t\t\t(Example: sAMAccountName, will search sAMAccountName for a match)\n", "--class=XXX\t\tSpecify objectClass (Default: user)\n" };

#ifndef HELP_ELEMENTS
   #define HELP_ELEMENTS(HELP_CMDLINE) (sizeof(HELP_CMDLINE) / sizeof(*HELP_CMDLINE))
#endif

const int TOTAL_HELP=HELP_ELEMENTS(HELP_CMDLINE)-1;

struct LDAP_CONNECTION
{
    LDAP *IO;
    int  AUTH_METHOD;
    int  LDAP_VER;
    int  LDAP_TCP_PORT;
    int  SCOPE;
    int  FN_RETURN;
    int  ATTRS_ONLY;
    int  ENTRIES_FOUND;
    char *DN;
    char *LDAP_HOST;
    char *SEARCHBASE;
    char *FILTER;
    char *BIND_DN;
    char *BIND_PW;
    char *BASE_DN;
    char *VALUES;
    char *ATTRIBUTE;
    char *PHOTO_NAME;
    LDAPMessage *RESULT;
    LDAPMessage *ENTRY;
    LDAPMessage *ANSWER;
    LDAPMod MOD;
    LDAPMod *MODS[2];
    BerElement  *BER;
    struct berval BERVAL_PHOTO;
    struct berval *BERVALS[2];
    struct berval PHOTO_DATA;
    struct berval **LIST_OF_PHOTOS;
};

struct PROG_FUNCTION
{
    boolean POST;
    boolean GET;
    boolean COMPARE;
    boolean EXIT;
    boolean VERBOSE;
    boolean DEBUG;
    boolean BRIEF;
    boolean HELP;
    boolean QUIET;
    boolean TEST;
    boolean COLOR;
    boolean UNIFORM;
    boolean VERSION;
};

// Char Strings to store ANSI color codes IF color enabled
char _CDA[64];
char _CLB[64];
char _CLG[64];
char _CLR[64];
char _CY[64];
char _CN[64];
char _CP[64];
char _CC[64];

typedef struct LDAP_CONNECTION LDAP_CONNECTION;
typedef struct PROG_FUNCTION PROG_FUNCTION;

// Self Explanitory Function sets the programs default behavior
PROG_FUNCTION SET_DEFAULT_FUNCTION( void )
{
    PROG_FUNCTION OUT;
    OUT.POST=FALSE;
    OUT.GET=FALSE;
    OUT.COMPARE=FALSE;
    OUT.EXIT=FALSE;
    OUT.VERBOSE=FALSE;
    OUT.DEBUG=FALSE;
    OUT.BRIEF=FALSE;
    OUT.HELP=FALSE;
    OUT.QUIET=FALSE;
    OUT.TEST=FALSE;
    OUT.COLOR=TRUE;
    OUT.UNIFORM=FALSE;
    OUT.VERSION=FALSE;
    return(OUT);
};

// Self Explanitory Function
void  SHOW_HELP(void)
{
    int COUNT=0;  
    while ( COUNT < TOTAL_HELP )
    {
        COUNT++;
        printf("%s%s%s",  _CC, HELP_CMDLINE[COUNT], _CN);
    }
    printf("\n\n");
};

// Function to display formatted in color the following:
//    Command executed, Version Number, and the Author
// Function does expect all variables except CMD to be constants
void SHOW_HEADER(char *CMD)
{
    printf("%s%-34s%s\tVersion: %s%1.2f\n", _CLR, CMD,_CLG,_CP,VERSION);
    printf("%sBy: %s%-30s%s\tDated:   %s%s%s\n\n", _CLR, _CY, AUTHOR, _CLG, _CP, DATED, _CN);
};

// Function that displays boolean value
void SHOW_BOOLEAN( boolean IN )
{
    if ( IN == TRUE ) { printf("%sTrue%s\n", _CLG, _CN); }
    if ( IN == FALSE ) { printf("%sFalse%s\n", _CLR, _CN); }
};

// Function draws a Dark Grey Line composed of '-' the length of LEN
void DRAW_LINE( int LEN )
{
    int COUNT=0;
    printf("%s", _CY);
    while( COUNT < LEN )
    {
        COUNT++;
        printf("-");
    }
    printf("%s\n", _CN);
};

// Function gets JPG file stored in LDAP and writes it to the disk
int GET_LDAP_JPG( LDAP_CONNECTION IN )
{
  struct berval **list_of_photos;
  char *ATTRS[]={"jpegPhoto", NULL};
  FILE *OUT;
  IN.ATTRS_ONLY=0;
  IN.ENTRIES_FOUND=0;
  int i=0;
  int RETVAL=0;

  printf( "%sConnecting to host %s%s%s at port %s%d%s...%s\n", _CLB, _CY, IN.LDAP_HOST, _CLB, _CY, IN.LDAP_TCP_PORT, _CLB, _CN );
  DRAW_LINE(75);

  if ( (IN.IO = ldap_init(IN.LDAP_HOST, IN.LDAP_TCP_PORT)) == NULL )	{ perror( "ldap_init failed" ); exit( EXIT_FAILURE ); }
  else						{ printf("%sGenerated %sLDAP %shandle.%s\n", _CLB, _CY, _CLB, _CN); }

  IN.FN_RETURN = ldap_set_option(IN.IO, LDAP_OPT_PROTOCOL_VERSION, &IN.LDAP_VER);
  if ( IN.FN_RETURN != LDAP_OPT_SUCCESS )	{ ldap_perror(IN.IO, "ldap_set_option failed!"); exit(EXIT_FAILURE); }
  else						{ printf("%sSet %sLDAP %sClient Version %s%d%s. %s\n", _CLB, _CY, _CLB, _CP, IN.LDAP_VER, _CLB, _CN); }

  IN.FN_RETURN = ldap_simple_bind_s(IN.IO, IN.BIND_DN, IN.BIND_PW );
  if ( IN.FN_RETURN != LDAP_SUCCESS )		{ fprintf(stderr, "%sldap_simple_bind_s: %s%s%s\n", _CLB, _CLR, ldap_err2string(IN.FN_RETURN), _CN); exit(EXIT_FAILURE); }
  else						{ printf("%sLDAP %sConnection %sSuccessful%s.%s\n", _CY, _CLB, _CLG, _CLB, _CN); }

  if ( IN.FILTER == NULL )			{ fprintf(stderr, "%sNo %sLDAP %sFilter Defined%s\n", _CLR, _CY, _CLB, _CN); exit(EXIT_FAILURE); }
  else						{ printf("%sLDAP %sFilter: %s%s\n", _CY, _CLB, IN.FILTER, _CN); }

  IN.FN_RETURN = ldap_search_s(IN.IO, IN.BASE_DN, IN.SCOPE, IN.FILTER, ATTRS, IN.ATTRS_ONLY, &IN.ANSWER);
  if ( IN.FN_RETURN != LDAP_SUCCESS )		{ fprintf(stderr, "%sldap_search_s: %s%s%s\n", _CLB, _CLR, ldap_err2string(IN.FN_RETURN), _CN); exit(EXIT_FAILURE); }
  else						{ printf("%sLDAP %sSearch %sSuccessful%s.%s\n", _CY, _CLB, _CLG, _CLB, _CN); }

  IN.ENTRIES_FOUND = ldap_count_entries(IN.IO, IN.ANSWER);
  if ( IN.ENTRIES_FOUND == 0 )			{ fprintf(stderr, "%sLDAP %sSearch did %snot %sreturn any data.%s\n", _CY, _CLB, _CLR, _CLB, _CN); exit(EXIT_FAILURE); }
  else						{ printf("%sLDAP %sSearch returned %s%d%s objects.%s\n", _CY, _CLB, _CP, IN.ENTRIES_FOUND, _CLB, _CN); }

  for ( IN.ENTRY = ldap_first_entry(IN.IO, IN.ANSWER); IN.ENTRY != NULL; IN.ENTRY = ldap_next_entry(IN.IO, IN.ENTRY))
  {
    /* Print the DN string of the object */
    IN.DN = ldap_get_dn(IN.IO, IN.ENTRY);
    printf("%sFound Object: %s%s%s\n", _CLB, _CP, IN.DN, _CN);

    // cycle through all returned attributes
    for ( IN.ATTRIBUTE = ldap_first_attribute(IN.IO, IN.ENTRY, &IN.BER); IN.ATTRIBUTE != NULL; IN.ATTRIBUTE = ldap_next_attribute(IN.IO, IN.ENTRY, IN.BER))
    {
      /* Print the attribute name */
      printf("%sFound Attribute: %s%s%s\n", _CLB, _CP, IN.ATTRIBUTE, _CN);
      while ( strcasecmp( IN.ATTRIBUTE, "jpegPhoto" ) != 0 ) {
        IN.ATTRIBUTE = ldap_next_attribute( IN.IO, IN.ENTRY, IN.BER );
      }
      /* Get the value of the attribute. */
      if ( ( list_of_photos = ldap_get_values_len( IN.IO, IN.ENTRY, IN.ATTRIBUTE ) ) != NULL )
      {
        printf("%sExtracting JPEG data from %sLDAP%s and saving it to %s%s%s\n", _CLB, _CY, _CLB, _CP, IN.PHOTO_NAME, _CN);
        /* Prepare to write the JPEG data to a file */
        if ( ( OUT = fopen( IN.PHOTO_NAME, "wb" ) ) == NULL )
        {
          perror( "fopen" );
          return( 1 );
        }
        /* Get the first JPEG. */
        IN.PHOTO_DATA = *list_of_photos[0];
        /* Write the JPEG data to a file */
        fwrite( IN.PHOTO_DATA.bv_val, IN.PHOTO_DATA.bv_len, 1, OUT );
        fclose( OUT );
        /* Free the attribute values from memory when done. */
        ldap_value_free_len( list_of_photos );
      }
    }
    ldap_memfree(IN.DN);
  }
  ldap_msgfree(IN.ANSWER);
  ldap_unbind(IN.IO);
  return(EXIT_SUCCESS);
};

int POST_LDAP_JPG( LDAP_CONNECTION IN )
{
    int RV = 0;
    char *ATTRS[]={"jpegPhoto", NULL};
    FILE *FILE_POINTER;
    long FILE_SIZE;
    char *IMAGE_BUFFER;

    printf( "%sConnecting to host %s%s%s at port %s%d%s...%s\n", _CLB, _CY, IN.LDAP_HOST, _CLB, _CY, IN.LDAP_TCP_PORT, _CLB, _CN );
    DRAW_LINE(75);

    if ( (IN.IO = ldap_init(IN.LDAP_HOST, IN.LDAP_TCP_PORT)) == NULL )    { perror( "ldap_init failed" ); exit( EXIT_FAILURE ); }
    else                                          { printf("%sGenerated %sLDAP %shandle.%s\n", _CLB, _CY, _CLB, _CN); }

    IN.FN_RETURN = ldap_set_option(IN.IO, LDAP_OPT_PROTOCOL_VERSION, &IN.LDAP_VER);
    if ( IN.FN_RETURN != LDAP_OPT_SUCCESS )       { ldap_perror(IN.IO, "ldap_set_option failed!"); exit(EXIT_FAILURE); }
    else                                          { printf("%sSet %sLDAP %sClient Version %s%d%s. %s\n", _CLB, _CY, _CLB, _CP, IN.LDAP_VER, _CLB, _CN); }

    IN.FN_RETURN = ldap_simple_bind_s(IN.IO, IN.BIND_DN, IN.BIND_PW );
    if ( IN.FN_RETURN != LDAP_SUCCESS )           { fprintf(stderr, "%sldap_simple_bind_s: %s%s%s\n", _CLB, _CLR, ldap_err2string(IN.FN_RETURN), _CN); exit(EXIT_FAILURE); }
    else                                          { printf("%sLDAP %sConnection %sSuccessful%s.%s\n", _CY, _CLB, _CLG, _CLB, _CN); }

    if ( IN.FILTER == NULL )                      { fprintf(stderr, "%sNo %sLDAP %sFilter Defined%s\n", _CLR, _CY, _CLB, _CN); exit(EXIT_FAILURE); }
    else                                          { printf("%sLDAP %sFilter: %s%s\n", _CY, _CLB, IN.FILTER, _CN); }

    printf("%sLDAP %sbind %sSuccessful%s\n", _CY, _CLB, _CLG, _CN);

    IN.FN_RETURN = ldap_search_s(IN.IO, IN.BASE_DN, IN.SCOPE, IN.FILTER, ATTRS, IN.ATTRS_ONLY, &IN.ANSWER);
    if ( IN.FN_RETURN != LDAP_SUCCESS )           { fprintf(stderr, "%sldap_search_s: %s%s%s\n", _CLB, _CLR, ldap_err2string(IN.FN_RETURN), _CN); exit(EXIT_FAILURE); }
    else                                          { printf("%sLDAP %sSearch %sSuccessful%s.%s\n", _CY, _CLB, _CLG, _CLB, _CN); }

    IN.ENTRIES_FOUND = ldap_count_entries(IN.IO, IN.ANSWER);
    if ( IN.ENTRIES_FOUND == 0 )                  { fprintf(stderr, "%sLDAP %sSearch did %snot %sreturn any data.%s\n", _CY, _CLB, _CLR, _CLB, _CN); exit(EXIT_FAILURE); }
    else                                          { printf("%sLDAP %sSearch returned %s%d%s objects.%s\n", _CY, _CLB, _CP, IN.ENTRIES_FOUND, _CLB, _CN); }

    for ( IN.ENTRY = ldap_first_entry(IN.IO, IN.ANSWER); IN.ENTRY != NULL; IN.ENTRY = ldap_next_entry(IN.IO, IN.ENTRY))
      {
         /* Print the DN string of the object */
         IN.DN = ldap_get_dn(IN.IO, IN.ENTRY);
         printf("%sFound Object: %s%s%s\n", _CLB, _CP, IN.DN, _CN);
      }

    DRAW_LINE(75);

    printf("%sReading: %s%s%s into %sbuffer: %s",_CLB, _CY, IN.PHOTO_NAME, _CLB, _CY, _CN);
    FILE_POINTER = fopen(IN.PHOTO_NAME, "rb");
    if (!FILE_POINTER)
      {
          printf("%s",_CLR);
          perror("Failed to open image file");
          printf("%s\n",_CN);
          return 1;
      }
    fseek(FILE_POINTER, 0, SEEK_END);
    FILE_SIZE = ftell(FILE_POINTER);
    fseek(FILE_POINTER, 0, SEEK_SET);
    IMAGE_BUFFER = (char*)malloc(FILE_SIZE);
    if (!IMAGE_BUFFER)
      {
          printf("%s",_CLR);
          perror("Memory allocation failed");
          fclose(FILE_POINTER);
          printf("%s\n",_CN);
          return 1;
      }
    fread(IMAGE_BUFFER, 1, FILE_SIZE, FILE_POINTER);
    fclose(FILE_POINTER);
    printf("%sSuccess%s\n", _CLG, _CN);

    printf("%sPreparing: %sBerValue%s structure for the image data %s", _CLB, _CY, _CLB, _CN);
    IN.BERVAL_PHOTO.bv_len = FILE_SIZE;
    IN.BERVAL_PHOTO.bv_val = IMAGE_BUFFER;
    IN.BERVALS[0] = &IN.BERVAL_PHOTO;
    IN.BERVALS[1] = NULL;
    printf("%sSuccess%s\n", _CLG, _CN);

    printf("%sPreparing: %sLDAPMod%s structure for the modify operation %s", _CLB, _CY, _CLB, _CN);
    IN.MOD.mod_op = LDAP_MOD_REPLACE | LDAP_MOD_BVALUES; // Use REPLACE or ADD as needed
    IN.MOD.mod_type = "jpegPhoto";
    IN.MOD.mod_vals.modv_bvals = IN.BERVALS;
    IN.MODS[0] = &IN.MOD;
    IN.MODS[1] = NULL; // Must be NULL terminated
    printf("%sSuccess%s\n", _CLG, _CN);

    printf("%sPerform the %sLDAP%s modify operation %s", _CLB, _CY, _CLB, _CN);
    RV = ldap_modify_ext_s(IN.IO, IN.DN, IN.MODS, NULL, NULL);
    if (RV != LDAP_SUCCESS)
      {
         fprintf(stderr, "ldap_modify_ext_s: %s\n", ldap_err2string(RV));
      }
    else
      {
         printf("%sSuccessfully%s added/replaced jpegPhoto for entry %s%s%s\n", _CLG, _CLB, _CY, IN.DN, _CN);
      }

    ldap_unbind_ext_s(IN.IO, NULL, NULL);
    free(IMAGE_BUFFER);

    return(RV);
}

void DISPLAY_OPTIONS(PROG_FUNCTION IN)
{
    printf("\n");
    DRAW_LINE(75);
    printf("%sMode:%s GET\t%sEnabled: ", _CLB, _CY, _CLB);
    SHOW_BOOLEAN(IN.GET);

    printf("%sMode:%s POST\t%sEnabled: ", _CLB, _CY, _CLB);
    SHOW_BOOLEAN(IN.POST);

    printf("%sMode:%s COMPARE\t%sEnabled: ", _CLB, _CY, _CLB);
    SHOW_BOOLEAN(IN.COMPARE);
    printf("\n");

    DRAW_LINE(75);
    printf("%sOption:%s VERBOSE\t%sEnabled: ", _CLB, _CY, _CLB);
    SHOW_BOOLEAN(IN.VERBOSE);

    printf("%sOption:%s COLOR\t%sEnabled: ", _CLB, _CY, _CLB);
    SHOW_BOOLEAN(IN.COLOR);

    printf("%sOption:%s HELP\t%sEnabled: ", _CLB, _CY, _CLB);
    SHOW_BOOLEAN(IN.HELP);

    printf("%sOption:%s BRIEF\t%sEnabled: ", _CLB, _CY, _CLB);
    SHOW_BOOLEAN(IN.BRIEF);

    printf("%sOption:%s TEST\t%sEnabled: ", _CLB, _CY, _CLB);
    SHOW_BOOLEAN(IN.TEST);

    printf("\n");
    DRAW_LINE(75);
    printf("\n");
};

int main( int argc, char *argv[] )
{
    CMDOPTS CMDLINE=PARSE_ARGS(argc, argv);	// Declare Data Structure CMDLINE   and initialize it with function PARSE_ARGS
    PROG_FUNCTION MODE=SET_DEFAULT_FUNCTION();	// Declare Data Structure MODE	    and set program defaults
    LDAP_CONNECTION DATA;			// Declare LDAP Structure DATA
    char TEMP[MAX_STRING];			// Declare String  TEMP     with a length of 512 Bytes
    char TEMP_CMD[MAX_STRING];			// Declare String  TEMP_CMD
    char *TEMP_FILTER;
    char *TEMP_OBJECTCLASS;
    int COUNT=0;
    int RETVAL;

    // ------------------------------- Parse Command line arguments ---------------------------------------
    while ( COUNT < CMDLINE.OPT_COUNT )		// Loop through all command line options that do not contain an '=' equal sign
    {
        COUNT++;				// Increase  COUNT by 1
        if ( CMDLINE.SWITCH[COUNT] != NULL && CMDLINE.SWITCH_ARGS[COUNT] == NULL )
        {
	      RETVAL = strcmp(CMDLINE.SWITCH[COUNT], "--brief");
              if ( RETVAL == 0 ) { MODE.BRIEF=TRUE; }

              RETVAL = strcmp(CMDLINE.SWITCH[COUNT], "--get");
              if ( RETVAL == 0 ) { MODE.GET=TRUE; MODE.POST=FALSE; MODE.COMPARE=FALSE; }

              RETVAL = strcmp(CMDLINE.SWITCH[COUNT], "--post");
              if ( RETVAL == 0 ) { MODE.GET=FALSE; MODE.POST=TRUE; MODE.COMPARE=FALSE; }

 	      RETVAL = strcmp(CMDLINE.SWITCH[COUNT], "--compare");
              if ( RETVAL == 0 ) { MODE.GET=FALSE; MODE.POST=FALSE; MODE.COMPARE=TRUE; }

	      RETVAL = strcmp(CMDLINE.SWITCH[COUNT], "--bw");
	      if ( RETVAL == 0) { MODE.COLOR=FALSE; }

              RETVAL = strcmp(CMDLINE.SWITCH[COUNT], "--color");
              if ( RETVAL == 0) { MODE.COLOR=TRUE; }

              RETVAL = strcmp(CMDLINE.SWITCH[COUNT], "--uniform");
              if ( RETVAL == 0) { MODE.UNIFORM=TRUE; }

              RETVAL = strcmp(CMDLINE.SWITCH[COUNT], "--test");
              if ( RETVAL == 0) { MODE.TEST=TRUE; }

              RETVAL = strcmp(CMDLINE.SWITCH[COUNT], "--quiet");
              if ( RETVAL == 0) { MODE.QUIET=TRUE; }

              RETVAL = strcmp(CMDLINE.SWITCH[COUNT], "--help");
              if ( RETVAL == 0) { MODE.HELP=TRUE; }

              RETVAL = strcmp(CMDLINE.SWITCH[COUNT], "--debug");
              if ( RETVAL == 0) { MODE.DEBUG=TRUE; }

              RETVAL = strcmp(CMDLINE.SWITCH[COUNT], "--verbose");
              if ( RETVAL == 0) { MODE.VERBOSE=TRUE; }

              RETVAL = strcmp(CMDLINE.SWITCH[COUNT], "--version");
              if ( RETVAL == 0) { MODE.VERSION=TRUE; }

	}
    }
    COUNT=0;					// Set COUNT back to 0
    while ( COUNT < CMDLINE.OPT_COUNT )		// Loop through all command line arguments that contains an '=' equal sign
    {
	COUNT++;
	if ( CMDLINE.SWITCH[COUNT] != NULL && CMDLINE.SWITCH_ARGS[COUNT] != NULL )
	{
	      strcpy(TEMP, CMDLINE.SWITCH_ARGS[COUNT] );
              RETVAL = strcmp(CMDLINE.SWITCH[COUNT], "--bind-dn");
              if ( RETVAL == 0 ) { DATA.BIND_DN = copyString( TEMP );      	}

              RETVAL = strcmp(CMDLINE.SWITCH[COUNT], "--bind-pw");
              if ( RETVAL == 0 ) { DATA.BIND_PW = copyString ( TEMP ); 		}

              RETVAL = strcmp(CMDLINE.SWITCH[COUNT], "--base-dn");
              if ( RETVAL == 0 ) { DATA.BASE_DN = copyString( TEMP );  		}

              RETVAL = strcmp(CMDLINE.SWITCH[COUNT], "--host");
              if ( RETVAL == 0 ) { DATA.LDAP_HOST = copyString( TEMP );     	}

              RETVAL = strcmp(CMDLINE.SWITCH[COUNT], "--attribute");
              if ( RETVAL == 0 ) { DATA.ATTRIBUTE = copyString( TEMP );     	}

              RETVAL = strcmp(CMDLINE.SWITCH[COUNT], "--attrib");
              if ( RETVAL == 0 ) { DATA.ATTRIBUTE = copyString( TEMP );    	}

              RETVAL = strcmp(CMDLINE.SWITCH[COUNT], "--filter");
              if ( RETVAL == 0 ) { TEMP_FILTER = copyString( TEMP );      	}

              RETVAL = strcmp(CMDLINE.SWITCH[COUNT], "--dn");
              if ( RETVAL == 0 ) { DATA.DN = copyString( TEMP );      		}

              RETVAL = strcmp(CMDLINE.SWITCH[COUNT], "--name");
              if ( RETVAL == 0 ) { DATA.SEARCHBASE = copyString( TEMP );     	}

              RETVAL = strcmp(CMDLINE.SWITCH[COUNT], "--scope");
              if ( RETVAL == 0 ) { DATA.SCOPE = atoi( TEMP );			}

              RETVAL = strcmp(CMDLINE.SWITCH[COUNT], "--port");
              if ( RETVAL == 0 ) { DATA.LDAP_TCP_PORT = atoi( TEMP );		}

              RETVAL = strcmp(CMDLINE.SWITCH[COUNT], "--ldap-ver");
              if ( RETVAL == 0 ) { DATA.LDAP_VER = atoi( TEMP );		}

              RETVAL = strcmp(CMDLINE.SWITCH[COUNT], "--photo");
              if ( RETVAL == 0 ) { DATA.PHOTO_NAME = copyString( TEMP );        }

              RETVAL = strcmp(CMDLINE.SWITCH[COUNT], "--class");
              if ( RETVAL == 0 ) { TEMP_OBJECTCLASS = copyString( TEMP );       }
	}
    }

    // ------------------------ Done with command line section of main -----------------------------------
    // Enable Colorized Text if True
    if ( MODE.COLOR == TRUE )
    {
	strcpy(_CDA, CDA);
        strcpy(_CLB, CLB);
        strcpy(_CLG, CLG);
        strcpy(_CLR, CLR);
        strcpy(_CY, CY);
        strcpy(_CN, CN);
        strcpy(_CP, CP);
        strcpy(_CC, CC);
    }

    //----------------------- Set some defaults if their not already set ---------------------------------
    // If there is no filename for the JPG, default it to photo.jpg
    if ( DATA.PHOTO_NAME == NULL ) { DATA.PHOTO_NAME = copyString("photo.jpg"); }

    // If there is no command line argument setting SQL server already, then set the default
    if ( DATA.LDAP_HOST == NULL ) { DATA.LDAP_HOST = copyString ("rodc.gigaware.lan"); }

    // If there is no command line argument setting SQL database already, then set the default
    if ( DATA.BASE_DN == NULL ) { DATA.BASE_DN = copyString ("OU=GigaWeston,DC=gigaware,DC=lan"); }

    // If there is no command line argument setting SQL username already, then set the default
    if ( DATA.BIND_DN == NULL ) { DATA.BIND_DN = copyString ("administrator@GIGAWARE.LAN"); }

    // if there is no command line argument setting SQL password already, then set the default
    if ( DATA.BIND_PW == NULL ) { DATA.BIND_PW = copyString ("Bl4ck3nd"); }

    if ( DATA.SEARCHBASE == NULL ) { MODE.EXIT=TRUE; }
    else
      {
         if ( TEMP_FILTER == NULL )
            {
		TEMP_FILTER = copyString("sAMAccountName");
            }
         if ( TEMP_OBJECTCLASS == NULL )
            {
		TEMP_OBJECTCLASS = copyString("user");
            }
         strcpy(TEMP, "(&(objectClass=");
         strcat(TEMP, TEMP_OBJECTCLASS);
         strcat(TEMP, ")(");
         strcat(TEMP, TEMP_FILTER);
         strcat(TEMP, "=");
	 strcat(TEMP, DATA.SEARCHBASE);
         strcat(TEMP, "))");
	 DATA.FILTER = copyString(TEMP);
	  
      }
    // If LDAP pert not set, set it to default
    if ( DATA.LDAP_TCP_PORT == 0 ) { DATA.LDAP_TCP_PORT=389; }

    // If  LDAP Search scope is not ser, We'll default to LDAP_SCOPE_SUBTREE
    if ( DATA.SCOPE == 0 ) { DATA.SCOPE=LDAP_SCOPE_SUBTREE; }

    // If LDAP Version isn't set, We'll default it to LDAP_VERSION3
    if ( DATA.LDAP_VER == 0 ) { DATA.LDAP_VER=LDAP_VERSION3; }

    // If LDAP Auth Method isn't set, We'll default it to LDAP_AUTH_SIMPLE
    if ( DATA.AUTH_METHOD == 0 ) { DATA.AUTH_METHOD=LDAP_AUTH_SIMPLE; }

    // If Boolean Quiet does not equal True
    if ( MODE.QUIET != TRUE )
      {
	if ( COUNT == 0 || MODE.VERSION == TRUE || MODE.GET == TRUE || MODE.POST == TRUE || MODE.HELP == TRUE ) { SHOW_HEADER(CMDLINE.RUN_CMD); }
      }

    if ( COUNT == 0 ) { printf("%sPlease run: %s%s --help%s for more information.%s\n\n", _CLB, _CLR, CMDLINE.RUN_CMD, _CLB, _CN); }

    // Display help message and exit, if selected
    if ( MODE.HELP == TRUE ) { SHOW_HELP(); MODE.EXIT=TRUE; }

    // If Boolean Exit is True then exit program here
    if ( MODE.EXIT == TRUE ) { exit(0); }

    // Show Options if Verbose is enabled
    if ( MODE.VERBOSE == TRUE ) { DISPLAY_OPTIONS(MODE); }

    // If POST is enabled run the POST function 
    if ( MODE.POST == TRUE )
      {
	RETVAL = POST_LDAP_JPG(DATA);
      }

    // If GET is enabled run the get function
    else if ( MODE.GET == TRUE )
      {
	RETVAL = GET_LDAP_JPG(DATA);
      }
    else
      {
        printf("%sError:%s No mode selected!%s\n", _CLR, _CLB, _CN);
	RETVAL=1;
      }
    exit(RETVAL);
};
