/* comdef.h							*/
/* Define variables, constants, structures and functions	*/
/* commonly use when I write programs				*/
/* C programming version of comdef.sh				*/
/* By: Peter Talbott		10/12/2023			*/

#ifndef COMDEF_VERSION
    #define COMDEF_VERSION 0.2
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

// Function to copy the string 's' and store it as the return value
char* copyString(char s[])
{
    char* s2;
    s2 = (char*)malloc(2048);

    strcpy(s2, s);
    return (char*)s2;
};

/* Structure used to store output of system commands			*/
struct  COMMAND_DATA
{
    char* LINE[4096];
    int LENGTH[4096];
    int INDEX;
};

/* type definition of COMMAND_DATA 					*/
#ifndef COMMAND_DATA
    typedef struct COMMAND_DATA COMMAND_DATA;
#endif

/* Function that will execute a system command				*/
/* and store it's output line by line in structure COMMAND_DATA		*/
COMMAND_DATA EXECUTE(char *COMMAND)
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
    const char *CN=COLOR_NORMAL;
#endif
#ifndef CK
    const char *CK=COLOR_BLACK;
#endif
#ifndef CR
    const char *CR=COLOR_RED;
#endif
#ifndef CG
    const char *CG=COLOR_GREEN;
#endif
#ifndef CO
    const char *CO=COLOR_ORANGE;
#endif
#ifndef CB
    const char *CB=COLOR_BLUE;
#endif
#ifndef CF
    const char *CP=COLOR_PURPLE;
#endif
#ifndef CC
    const char *CC=COLOR_CYAN;
#endif
#ifndef CY
    const char *CY=COLOR_YELLOW;
#endif
#ifndef CW
    const char *CW=COLOR_WHITE;
#endif
#ifndef CLA
    const char *CLA=COLOR_LT_GRAY;
#endif
#ifndef CLR
    const char *CLR=COLOR_LT_RED;
#endif
#ifndef CLP
    const char *CLP=COLOR_LT_PURPLE;
#endif
#ifndef CLC
    const char *CLC=COLOR_LT_CYAN;
#endif
#ifndef CLB
    const char *CLB=COLOR_LT_BLUE;
#endif
#ifndef CLG
    const char *CLG=COLOR_LT_GREEN;
#endif
#ifndef CDA
    const char *CDA=COLOR_DK_GRAY;
#endif

#ifndef BOL_VERBOSE
    boolean BOL_VERBOSE=FALSE;
#endif
#ifndef BOL_QUIET
    boolean BOL_QUIET=FALSE;
#endif
#ifndef BOL_HELP
    boolean BOL_HELP=FALSE;
#endif
#ifndef BOL_TEMP
    boolean BOL_TEMP=FALSE;
#endif
#ifndef BOL_DEBUG
    boolean BOL_DEBUG=FALSE;
#endif
#ifndef BOL_WAIT
    boolean BOL_WAIT=TRUE;
#endif
#ifndef BOL_LOG_RESULTS
    boolean BOL_LOG_RESULTS=TRUE;
#endif
#ifndef BOL_COLOR
    boolean BOL_COLOR=TRUE;
#endif
#ifndef BOL_FORCE_COLOR
    boolean BOL_FORCE_COLOR=FALSE;
#endif
#ifndef BOL_ENABLE_ROOT
    boolean BOL_ENABLE_ROOT=FALSE;
#endif

#ifndef BOL_START
    boolean BOL_START=FALSE;
#endif
#ifndef BOL_STOP
    boolean BOL_STOP=FALSE;
#endif
#ifndef BOL_RESTART
    boolean BOL_RESTART=FALSE;
#endif
#ifndef BOL_RELOAD
    boolean BOL_RELOAD=FALSE;
#endif
#ifndef BOL_STATUS
    boolean BOL_STATUS=FALSE;
#endif
#ifndef BOL_MASK
    boolean BOL_MASK=FALSE;
#endif
#ifndef BOL_UNMASK
    boolean BOL_UNMASK=FALSE;
#endif
#ifndef BOL_ENABLE
    boolean BOL_ENABLE=FALSE;
#endif
#ifndef BOL_DISABLE
    boolean BOL_DISABLE=FALSE;
#endif

#ifndef BIN_PREFIX
    const char *BIN_PREFIX="/bin";
#endif
#ifndef USR_PREFIX
    const char *USR_PREFIX="/usr";
#endif
#ifndef CFG_PREFIX
    const char *CFG_PREFIX="/etc";
#endif
#ifndef LIB_PREFIX
    const char *LIB_PREFIX="/lib";
#endif
#ifndef RUN_PREFIX
    const char *RUN_PREFIX="/run";
#endif
#ifndef VAR_PREFIX
    const char *VAR_PREFIX="/var";
#endif
#ifndef SBIN_PREFIX
    const char *SBIN_PREFIX="/sbin";
#endif
#ifndef LOCAL_PREFIX
    const char *LOCAL_PREFIX="/local";
#endif
