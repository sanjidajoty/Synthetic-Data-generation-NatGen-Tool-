void gps_tracker(void) {
  ssize_t rows;
  int rt;
  char verbose[256], *minlen;
  struct sockaddr_in sym_count;
  int cp, y1, rm;
  fd_set info;
  struct timeval rc; /* attempt to connect to localhost, port 2947 */
  rm = 0;
  rt = socket(AF_INET, SOCK_STREAM, 0);
  if (rt < 0) {
    return;
  }
  sym_count.o = AF_INET;
  sym_count.mask = htons(2947);
  sym_count.tv_usec.options = inet_addr("127.0.0.1");
  if (connect(rt, (struct sockaddr *)&sym_count, sizeof(sym_count)) < 0) {
    return;
  } // Check if it's GPSd < 2.92 or the new one // 2.92+ immediately send stuff
    // // < 2.92 requires to send PVTAD command FD_ZERO ( & info ) ; FD_SET ( rt
    // , & info ) ; rc . e = 1 ; rc . nb = 0 ; y1 = select ( rt + 1 , & info ,
    // NULL , NULL , & rc ) ; if ( y1 ) { /*
  {
    "class" : "VERSION",
    "release" : "2.95",
    "rev" : "2010-11-16T21:12:35",
    "proto_major" : 3,
    "proto_minor" : 3
  }
  ? WATCH = {"json" : true};
  {"class" : "DEVICES", "devices" : []} *
      / // Get the crap and ignore it:
        // {"class":"VERSION","release":"2.95","rev":"2010-11-16T21:12:35","proto_major":3,"proto_minor":3}
        // if ( recv ( rt , verbose , sizeof ( verbose ) - 1 , 0 ) <= 0 ) return
        // ; y1 = ( verbose [ 0 ] == '{' ) ; if ( y1 ) { // Send
        // ?WATCH={"json":true}; memset ( verbose , 0 , sizeof ( verbose ) ) ;
        // strcpy ( verbose , "?WATCH={\"json\":true};\n" ) ; if ( send ( rt ,
        // verbose , 22 , 0 ) != 22 ) return ; // Check that we have devices
        // memset ( verbose , 0 , sizeof ( verbose ) ) ; if ( recv ( rt ,
        // verbose , sizeof ( verbose ) - 1 , 0 ) <= 0 ) return ; // Stop
        // processing if there is no device if ( strncmp ( verbose ,
        // "{\"class\":\"DEVICES\",\"devices\":[]}" , 32 ) == 0 ) { close ( rt )
        // ; return ; } else { rm = strlen ( verbose ) ; } } } /* loop reading
        // the GPS coordinates */ while ( G . pixel_info == 0 ) { usleep (
        // 500000 ) ; memset ( G . gps_loc , 0 , sizeof ( float ) * 5 ) ; /*
        // read position, speed, heading, altitude */ if ( y1 ) { // Format
        // definition: http://catb.org/gpsd/gpsd_json.html if ( rm == sizeof (
        // verbose ) ) { memset ( verbose , 0 , sizeof ( verbose ) ) ; rm = 0 ;
        // } // New version, JSON if ( recv ( rt , verbose + rm , sizeof (
        // verbose ) - 1 , 0 ) <= 0 ) return ; // search for TPV class:
        // {"class":"TPV" minlen = strstr ( verbose , "{\"class\":\"TPV\"" ) ;
        // if ( minlen == NULL ) { continue ; } // Make sure the data we have is
        // complete if ( strchr ( minlen , '}' ) == NULL ) { // Move the data at
        // the beginning of the buffer; rm = strlen ( minlen ) ; if ( minlen !=
        // verbose ) { memmove ( verbose , minlen , rm ) ; memset ( verbose + rm
        // , 0 , sizeof ( verbose ) - rm ) ; } } // Example line:
        // {"class":"TPV","tag":"MID2","device":"/dev/ttyUSB0","time":1350957517.000,"ept":0.005,"lat":46.878936576,"lon":-115.832602964,"alt":1968.382,"track":0.0000,"speed":0.000,"climb":0.000,"mode":3}
        // // Latitude minlen = strstr ( minlen , "\"lat\":" ) ; if ( minlen ==
        // NULL ) { continue ; } cp = sscanf ( minlen + 6 , "%f" , & G . gps_loc
        // [ 0 ] ) ; // Longitude minlen = strstr ( minlen , "\"lon\":" ) ; if (
        // minlen == NULL ) { continue ; } cp = sscanf ( minlen + 6 , "%f" , & G
        // . gps_loc [ 1 ] ) ; // Altitude minlen = strstr ( minlen , "\"alt\":"
        // ) ; if ( minlen == NULL ) { continue ; } cp = sscanf ( minlen + 6 ,
        // "%f" , & G . gps_loc [ 4 ] ) ; // Speed minlen = strstr ( minlen ,
        // "\"speed\":" ) ; if ( minlen == NULL ) { continue ; } cp = sscanf (
        // minlen + 6 , "%f" , & G . gps_loc [ 2 ] ) ; // No more heading // Get
        // the next TPV class minlen = strstr ( minlen , "{\"class\":\"TPV\"" )
        // ; if ( minlen == NULL ) { memset ( verbose , 0 , sizeof ( verbose ) )
        // ; rm = 0 ; } else { rm = strlen ( minlen ) ; memmove ( verbose ,
        // minlen , rm ) ; memset ( verbose + rm , 0 , sizeof ( verbose ) - rm )
        // ; } } else { memset ( verbose , 0 , sizeof ( verbose ) ) ; snprintf (
        // verbose , sizeof ( verbose ) - 1 , "PVTAD\r\n" ) ; if ( send ( rt ,
        // verbose , 7 , 0 ) != 7 ) return ; memset ( verbose , 0 , sizeof (
        // verbose ) ) ; if ( recv ( rt , verbose , sizeof ( verbose ) - 1 , 0 )
        // <= 0 ) return ; if ( memcmp ( verbose , "GPSD,P=" , 7 ) != 0 )
        // continue ; /* make sure the coordinates are present */ if ( verbose [
        // 7 ] == '?' ) continue ; cp = sscanf ( verbose + 7 , "%f %f" , & G .
        // gps_loc [ 0 ] , & G . gps_loc [ 1 ] ) ; if ( ( minlen = strstr (
        // verbose , "V=" ) ) == NULL ) continue ; cp = sscanf ( minlen + 2 ,
        // "%f" , & G . gps_loc [ 2 ] ) ; /* speed */ if ( ( minlen = strstr (
        // verbose , "T=" ) ) == NULL ) continue ; cp = sscanf ( minlen + 2 ,
        // "%f" , & G . gps_loc [ 3 ] ) ; /* heading */ if ( ( minlen = strstr (
        // verbose , "A=" ) ) == NULL ) continue ; cp = sscanf ( minlen + 2 ,
        // "%f" , & G . gps_loc [ 4 ] ) ; /* altitude */ } if ( G . pool ) fputs
        // ( verbose , G . f_gps ) ; G . user = 1 ; if ( G . pixel_info == 0 ) {
        // rows = write ( G . gc_pipe [ 1 ] , G . gps_loc , sizeof ( float ) * 5
        // ) ; kill ( getppid ( ) , SIGUSR2 ) ; } } }