/* comdef.h							*/
/* Define variables, constants, structures and functions	*/
/* commonly use when I write programs				*/
/* C programming version of comdef.sh				*/
/* By: Peter Talbott		10/12/2023			*/

#ifndef COMDEF_VERSION
    #define COMDEF_VERSION 0.4
#endif

#ifndef TRUE
    #define TRUE  1     		/* Boolean True */
#endif

#ifndef FALSE
    #define FALSE 0     		/* Boolean False */
#endif

#ifndef SUCCESS
    #define SUCCESS 0                   /* Boolean False */
#endif

#ifndef FAILURE
    #define FAILURE 1                   /* Boolean False */
#endif

#ifndef boolean
    typedef int boolean;		/* type definition boolean */
#endif

// Added in Version 0.3
#ifndef EXEC_PATH
    static const char *EXEC_PATH[6] = { "/bin", "/sbin", "/usr/bin", "/usr/sbin", "/usr/local/bin", "/usr/local/sbin" };
#endif

// Optimized for memory efficiency in version 0.4
static inline char* copyString(char s[])
{
    if (s == NULL) return NULL;

    // Allocate exactly what is needed
    char* s2 = (char*)malloc(strlen(s) + 1);
    if (s2 != NULL) {
        strcpy(s2, s);
    }
    return s2;
};

// retied old copyString code
// Function to copy the string 's' and store it as the return value
//char* copyString(char s[])
//{
//    char* s2;
//    s2 = (char*)malloc(2048);
//
//    strcpy(s2, s);
//    return (char*)s2;
//};

/* Structure used to store output of system commands			*/
struct  COMMAND_DATA
{
    char* LINE[4096];
    int LENGTH[4096];
    int INDEX;
};

//  Data structure used for command line binaries
//  Added version 0.3
struct COMMAND_BIN
{
    char *NAME[4096];
    char *DESCRIPTION[4096];
    char *OWNER[4096];
    char *GROUP[4096];
    char *DATE[4096];
    char *ATTRIBUTES[4096];
    long SIZE[4096];
    short INDEX;
};

/* type definition of COMMAND_DATA 					*/
#ifndef COMMAND_DATA
    typedef struct COMMAND_DATA COMMAND_DATA;
#endif

#ifndef COMMAND_BIN
    typedef struct COMMAND_BIN COMMAND_BIN;
#endif

// Added in Ver 0.3
#ifndef STAT
    typedef struct stat STAT;
#endif

/* Function that will execute a system command				*/
/* and store it's output line by line in structure COMMAND_DATA		*/
static inline COMMAND_DATA EXECUTE(char *COMMAND)
{
    COMMAND_DATA OUTPUT;
    FILE *INPUT;
    size_t NREAD;
    size_t LEN=0;
    int LINE_INDEX=0;

    INPUT = popen(COMMAND, "r");
    if(INPUT==NULL)
    {
         perror("Shell execution error");
         exit(EXIT_FAILURE);
    }
    while ((NREAD = getline(&OUTPUT.LINE[LINE_INDEX], &LEN, INPUT)) != -1)
    {
	OUTPUT.LENGTH[LINE_INDEX]=NREAD;
	LINE_INDEX++;
    }
    pclose(INPUT);
    OUTPUT.INDEX=LINE_INDEX-1;
    return OUTPUT;
};

/* ANSI Color Definitions */
#ifndef COLOR_NORMAL
    #define COLOR_NORMAL "\033[0m"
#endif
#ifndef COLOR_BLACK
    #define COLOR_BLACK "\033[0;30m"
#endif
#ifndef COLOR_RED
    #define COLOR_RED "\033[0;31m"
#endif
#ifndef COLOR_GREEN
    #define COLOR_GREEN "\033[0;32m"
#endif
#ifndef COLOR_ORANGE
    #define COLOR_ORANGE "\033[0;33m"
#endif
#ifndef COLOR_BLUE
    #define COLOR_BLUE "\033[0;34m"
#endif
#ifndef COLOR_PURPLE
    #define COLOR_PURPLE "\033[0;35m"
#endif
#ifndef COLOR_CYAN
    #define COLOR_CYAN "\033[0;36m"
#endif
#ifndef COLOR_LT_GRAY
    #define COLOR_LT_GRAY "\033[0;37m"
#endif
#ifndef COLOR_DK_GRAY
    #define COLOR_DK_GRAY "\033[1;30m"
#endif
#ifndef COLOR_LT_RED
    #define COLOR_LT_RED "\033[1;31m"
#endif
#ifndef COLOR_LT_GREEN
    #define COLOR_LT_GREEN "\033[1;32m"
#endif
#ifndef COLOR_YELLOW
    #define COLOR_YELLOW "\033[1;33m"
#endif
#ifndef COLOR_LT_BLUE
    #define COLOR_LT_BLUE "\033[1;34m"
#endif
#ifndef COLOR_LT_PURPLE
    #define COLOR_LT_PURPLE "\033[1;35m"
#endif
#ifndef COLOR_LT_CYAN
    #define COLOR_LT_CYAN "\033[1;36m"
#endif
#ifndef COLOR_WHITE
    #define COLOR_WHITE "\033[1;37m"
#endif

/* ANSI Color Short hand definitions */
#ifndef  CN
    static const char *CN=COLOR_NORMAL;
#endif
#ifndef CK
    static const char *CK=COLOR_BLACK;
#endif
#ifndef CR
    static const char *CR=COLOR_RED;
#endif
#ifndef CG
    static const char *CG=COLOR_GREEN;
#endif
#ifndef CO
    static const char *CO=COLOR_ORANGE;
#endif
#ifndef CB
    static const char *CB=COLOR_BLUE;
#endif
#ifndef CF
    static const char *CP=COLOR_PURPLE;
#endif
#ifndef CC
    static const char *CC=COLOR_CYAN;
#endif
#ifndef CY
    static const char *CY=COLOR_YELLOW;
#endif
#ifndef CW
    static const char *CW=COLOR_WHITE;
#endif
#ifndef CLA
    static const char *CLA=COLOR_LT_GRAY;
#endif
#ifndef CLR
    static const char *CLR=COLOR_LT_RED;
#endif
#ifndef CLP
    static const char *CLP=COLOR_LT_PURPLE;
#endif
#ifndef CLC
    static const char *CLC=COLOR_LT_CYAN;
#endif
#ifndef CLB
    static const char *CLB=COLOR_LT_BLUE;
#endif
#ifndef CLG
    static const char *CLG=COLOR_LT_GREEN;
#endif
#ifndef CDA
    static const char *CDA=COLOR_DK_GRAY;
#endif

#ifndef BOL_VERBOSE
    static boolean BOL_VERBOSE=FALSE;
#endif
#ifndef BOL_QUIET
    static boolean BOL_QUIET=FALSE;
#endif
#ifndef BOL_HELP
    static boolean BOL_HELP=FALSE;
#endif
#ifndef BOL_TEMP
    static boolean BOL_TEMP=FALSE;
#endif
#ifndef BOL_DEBUG
    static boolean BOL_DEBUG=FALSE;
#endif
#ifndef BOL_WAIT
    static boolean BOL_WAIT=TRUE;
#endif
#ifndef BOL_LOG_RESULTS
    static boolean BOL_LOG_RESULTS=TRUE;
#endif
#ifndef BOL_COLOR
    static boolean BOL_COLOR=TRUE;
#endif
#ifndef BOL_FORCE_COLOR
    static boolean BOL_FORCE_COLOR=FALSE;
#endif
#ifndef BOL_ENABLE_ROOT
    static boolean BOL_ENABLE_ROOT=FALSE;
#endif

#ifndef BOL_START
    static boolean BOL_START=FALSE;
#endif
#ifndef BOL_STOP
    static boolean BOL_STOP=FALSE;
#endif
#ifndef BOL_RESTART
    static boolean BOL_RESTART=FALSE;
#endif
#ifndef BOL_RELOAD
    static boolean BOL_RELOAD=FALSE;
#endif
#ifndef BOL_STATUS
    static boolean BOL_STATUS=FALSE;
#endif
#ifndef BOL_MASK
    static boolean BOL_MASK=FALSE;
#endif
#ifndef BOL_UNMASK
    static boolean BOL_UNMASK=FALSE;
#endif
#ifndef BOL_ENABLE
    static boolean BOL_ENABLE=FALSE;
#endif
#ifndef BOL_DISABLE
    static boolean BOL_DISABLE=FALSE;
#endif

#ifndef BIN_PREFIX
    static const char *BIN_PREFIX="/bin";
#endif
#ifndef USR_PREFIX
    static const char *USR_PREFIX="/usr";
#endif
#ifndef CFG_PREFIX
    static const char *CFG_PREFIX="/etc";
#endif
#ifndef LIB_PREFIX
    static const char *LIB_PREFIX="/lib";
#endif
#ifndef RUN_PREFIX
    static const char *RUN_PREFIX="/run";
#endif
#ifndef VAR_PREFIX
    static const char *VAR_PREFIX="/var";
#endif
#ifndef SBIN_PREFIX
    static const char *SBIN_PREFIX="/sbin";
#endif
#ifndef LOCAL_PREFIX
    static const char *LOCAL_PREFIX="/local";
#endif

// function checks if FILENAME exists
// Added Version 0.3
// returns TRUE if exists, FALSE if it doesn't
static inline int FILE_EXISTS(char *FILENAME)
{
    FILE *POINTER;
    int RETVAL=FALSE;
    if ((POINTER = fopen(FILENAME, "r")))
    {
        fclose(POINTER);
        RETVAL=TRUE;
    }
    return(RETVAL);
};

// function checks EXEC_PATH for binary named FILENAME
// Added version 0.3
// if successful returns full path/file
// if failure returns NULL
static inline COMMAND_BIN GETBIN(char FILENAME[])
{
    COMMAND_BIN OUT;
    STAT ST;
    char TEMP[4096];
    int RETVAL=FALSE;
    int LOOP_INDEX=-1;
    OUT.INDEX=-1;
    while ( LOOP_INDEX <= 5 )
    {
         LOOP_INDEX++;
         strcpy(TEMP,EXEC_PATH[LOOP_INDEX]);
         strcat(TEMP,"/");
         strcat(TEMP,FILENAME);
         RETVAL=FILE_EXISTS(TEMP);
         if ( RETVAL == TRUE )
         {
            OUT.INDEX++;
	    OUT.NAME[OUT.INDEX] = (char*)malloc(4096);
	    OUT.NAME[OUT.INDEX] = copyString(TEMP);
	    stat(FILENAME, &ST);
	    OUT.SIZE[OUT.INDEX] = ST.st_size;
	 }
    }
    return OUT;
};
