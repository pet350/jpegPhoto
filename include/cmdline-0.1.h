// cmdline.h
// Header file for reading, parsing returning
// variables on the command line
// Peter Talbott
// October 29, 2023

#ifndef DELIMITER
    static const char *DELIMITER="=";
#endif

// Define a variable structure
struct COMMAND_OPTIONS
{
    boolean BOL_START;
    boolean BOL_STOP;
    boolean BOL_HELP;
    boolean BOL_VERSION;
    boolean BOL_VERBOSE;
    boolean BOL_DEBUG;
    boolean BOL_QUIET;
    boolean BOL_BRIEF;
    boolean BOL_STATUS;
    boolean BOL_ENABLE;
    boolean BOL_DISABLE;
    boolean BOL_MASK;
    boolean BOL_UNMASK;
    boolean BOL_TEST;
    boolean BOL_COLOR;
    boolean BOL_FORCE;
    boolean BOL_CHECK;
    boolean HAS_ARGS[4096];
    int OPT_COUNT;
    char *RUN_CMD;
    char *SWITCH[4096];
    char *SWITCH_ARGS[4096];
};

// Create a typedef of the structure above
typedef struct COMMAND_OPTIONS CMDOPTS;

// Function to parse command line options
static inline CMDOPTS PARSE_ARGS( int argc, char *argv[] )
{
    //Define Variables within the scope of this function
    CMDOPTS OUT;
    int INDEX=-1;
    int RETVAL=0;
    char *OPTIONS;

    // Set Variables to thier defaults
    OUT.RUN_CMD=copyString(argv[0]);
    OUT.BOL_START=FALSE;
    OUT.BOL_STOP=FALSE;
    OUT.BOL_HELP=FALSE;
    OUT.BOL_VERSION=FALSE;
    OUT.BOL_DEBUG=FALSE;
    OUT.BOL_VERBOSE=FALSE;
    OUT.BOL_QUIET=FALSE;
    OUT.BOL_BRIEF=FALSE;
    OUT.BOL_STATUS=FALSE;
    OUT.BOL_ENABLE=FALSE;
    OUT.BOL_DISABLE=FALSE;
    OUT.BOL_MASK=FALSE;
    OUT.BOL_UNMASK=FALSE;
    OUT.BOL_TEST=FALSE;
    OUT.BOL_COLOR=FALSE;
    OUT.BOL_FORCE=FALSE;
    OUT.BOL_CHECK=FALSE;
    OUT.OPT_COUNT=0;

    // Check and see if there are any command line
    if ( argc > 1 )
    {
      // Loop throuhg all the command line arguments word for word
      while ( OUT.OPT_COUNT < argc )
      {
          OUT.OPT_COUNT++;
	  INDEX=-1;
          // Store the data in "argv[OUT.OPT_COUNT]" up to the = delimiter into OPTIONS
    	  OPTIONS = strtok(argv[OUT.OPT_COUNT], DELIMITER);
          // Check to see if there is data stored in OPTIONS
	  if ( OPTIONS != NULL )
	  {
	      while ( OPTIONS != NULL )
	      {
		  INDEX++;
                  // Store whats before the delimiter into OUT.SWITCH[OUT.OPT_COUNT]
                  if ( INDEX == 0 )
		  {
			OUT.HAS_ARGS[OUT.OPT_COUNT]=FALSE;
			OUT.SWITCH[OUT.OPT_COUNT]=copyString(OPTIONS);
		  }
		  // Store whats after the delimiter into OUT.SWITCH_ARGS[OUT.OPT_COUNT]
		  if ( INDEX > 0 )
		  {
			OUT.HAS_ARGS[OUT.OPT_COUNT]=TRUE;
			OUT.SWITCH_ARGS[OUT.OPT_COUNT]=copyString(OPTIONS);
		  }
		  // Get more data after delimiter, if there  is any and store it into OPTIONS
		  OPTIONS = strtok(NULL,DELIMITER);
	      }
	      // here we'll check to see if we need to set any booleans to TRUE useing strcmp
	      RETVAL = strcmp(OUT.SWITCH[OUT.OPT_COUNT], "start");
	      if ( RETVAL == 0 )
	      {
		  OUT.BOL_STOP=FALSE;
		  OUT.BOL_START=TRUE;
	      }
              RETVAL = strcmp(OUT.SWITCH[OUT.OPT_COUNT], "stop");
	      if ( RETVAL == 0 )
	      {
		  OUT.BOL_STOP=TRUE;
		  OUT.BOL_START=FALSE;
	      }
	      RETVAL = strcmp(OUT.SWITCH[OUT.OPT_COUNT], "restart");
	      if ( RETVAL == 0 )
	      {
		  OUT.BOL_STOP=TRUE;
		  OUT.BOL_START=TRUE;
	      }
	      RETVAL = strcmp(OUT.SWITCH[OUT.OPT_COUNT], "--verbose");
	      if ( RETVAL == 0 )
	      {
		  OUT.BOL_QUIET=FALSE;
		  OUT.BOL_VERBOSE=TRUE;
	      }
	      RETVAL = strcmp(OUT.SWITCH[OUT.OPT_COUNT], "--help");
              if ( RETVAL == 0 )
              {
                  OUT.BOL_HELP=TRUE;
		  OUT.BOL_STOP=FALSE;
		  OUT.BOL_START=FALSE;
              }
	      RETVAL = strcmp(OUT.SWITCH[OUT.OPT_COUNT], "--version");
	      if ( RETVAL == 0 )
	      {
		  OUT.BOL_VERSION=TRUE;
	      }
	      RETVAL = strcmp(OUT.SWITCH[OUT.OPT_COUNT], "--debug");
	      if ( RETVAL == 0 )
              {
                  OUT.BOL_DEBUG=TRUE;
		  OUT.BOL_QUIET=FALSE;
              }
              RETVAL = strcmp(OUT.SWITCH[OUT.OPT_COUNT], "--quiet");
              if ( RETVAL == 0 )
              {
		  OUT.BOL_VERBOSE=FALSE;
		  OUT.BOL_DEBUG=FALSE;
                  OUT.BOL_QUIET=TRUE;
              }
              RETVAL = strcmp(OUT.SWITCH[OUT.OPT_COUNT], "--status");
              if ( RETVAL == 0 )
              {
                  OUT.BOL_STATUS=TRUE;
              }
              RETVAL = strcmp(OUT.SWITCH[OUT.OPT_COUNT], "--enable");
              if ( RETVAL == 0 )
              {
                  OUT.BOL_ENABLE=TRUE;
              }
              RETVAL = strcmp(OUT.SWITCH[OUT.OPT_COUNT], "--disable");
              if ( RETVAL == 0 )
              {
                  OUT.BOL_DISABLE=TRUE;
              }
              RETVAL = strcmp(OUT.SWITCH[OUT.OPT_COUNT], "--test");
              if ( RETVAL == 0 )
              {
                  OUT.BOL_TEST=TRUE;
              }
              RETVAL = strcmp(OUT.SWITCH[OUT.OPT_COUNT], "--mask");
              if ( RETVAL == 0 )
              {
                  OUT.BOL_MASK=TRUE;
              }
              RETVAL = strcmp(OUT.SWITCH[OUT.OPT_COUNT], "--unmask");
              if ( RETVAL == 0 )
              {
                  OUT.BOL_UNMASK=TRUE;
              }
              RETVAL = strcmp(OUT.SWITCH[OUT.OPT_COUNT], "--color");
              if ( RETVAL == 0 )
              {
                  OUT.BOL_COLOR=TRUE;
              }
              RETVAL = strcmp(OUT.SWITCH[OUT.OPT_COUNT], "--force");
              if ( RETVAL == 0 )
              {
                  OUT.BOL_FORCE=TRUE;
              }
              RETVAL = strcmp(OUT.SWITCH[OUT.OPT_COUNT], "--check");
              if ( RETVAL == 0 )
              {
                  OUT.BOL_CHECK=TRUE;
              }
              RETVAL = strcmp(OUT.SWITCH[OUT.OPT_COUNT], "--brief");
              if ( RETVAL == 0 )
	      {
		  OUT.BOL_BRIEF=TRUE;
	      }
	  // Done with IF OPTIONS != NULL statement
	  }
          OPTIONS = strtok(NULL, DELIMITER);
      // Done with WHILE OUT.OPT_COUNT < argc loop
      }
    // Done with IF argc > 1 statement
    }
    return OUT;
};


