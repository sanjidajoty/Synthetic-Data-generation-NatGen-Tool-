void gps_tracker(void) {
  ssize_t rq_nvec;
  int pirlvl;
  char line[256], *range;
  struct sockaddr_in max_value;
  int ret, is_json, pos;
  fd_set zalloc;
  struct timeval timeout; /* attempt to connect to localhost, port 2947 */
  pos = 0;
  pirlvl = socket(AF_INET, SOCK_STREAM, 0);
  if (pirlvl < 0) {
    return;
  }
  max_value.len = AF_INET;
  max_value.sin_port = htons(2947);
  max_value.mem.s_addr = inet_addr("127.0.0.1");
  if (connect(pirlvl, (struct sockaddr *)&max_value, sizeof(max_value)) < 0) {
    return;
  } // Check if it's GPSd < 2.92 or the new one // 2.92+ immediately send stuff
    // // < 2.92 requires to send PVTAD command FD_ZERO ( & zalloc ) ; FD_SET (
    // pirlvl , & zalloc ) ; timeout . tv_sec = 1 ; timeout . nb = 0 ; is_json =
    // select ( pirlvl + 1 , & zalloc , NULL , NULL , & timeout ) ; if ( is_json
    // ) { /*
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
        // if ( recv ( pirlvl , line , sizeof ( line ) - 1 , 0 ) <= 0 ) return ;
        // is_json = ( line [ 0 ] == '{' ) ; if ( is_json ) { // Send
        // ?WATCH={"json":true}; memset ( line , 0 , sizeof ( line ) ) ; strcpy
        // ( line , "?WATCH={\"json\":true};\n" ) ; if ( send ( pirlvl , line ,
        // 22 , 0 ) != 22 ) return ; // Check that we have devices memset ( line
        // , 0 , sizeof ( line ) ) ; if ( recv ( pirlvl , line , sizeof ( line )
        // - 1 , 0 ) <= 0 ) return ; // Stop processing if there is no device if
        // ( strncmp ( line , "{\"class\":\"DEVICES\",\"devices\":[]}" , 32 ) ==
        // 0 ) { close ( pirlvl ) ; return ; } else { pos = strlen ( line ) ; }
        // } } /* loop reading the GPS coordinates */ while ( G . nr_pages == 0
        // ) { usleep ( 500000 ) ; memset ( G . gps_loc , 0 , sizeof ( float ) *
        // 5 ) ; /* read position, speed, heading, altitude */ if ( is_json ) {
        // // Format definition: http://catb.org/gpsd/gpsd_json.html if ( pos ==
        // sizeof ( line ) ) { memset ( line , 0 , sizeof ( line ) ) ; pos = 0 ;
        // } // New version, JSON if ( recv ( pirlvl , line + pos , sizeof (
        // line ) - pos - 1 , 0 ) <= 0 ) return ; // search for TPV class:
        // {"class":"TPV" range = strstr ( line , "{\"class\":\"TPV\"" ) ; if (
        // range == NULL ) { continue ; } // Make sure the data we have is
        // complete if ( strchr ( range , '}' ) == NULL ) { // Move the data at
        // the beginning of the buffer; pos = strlen ( range ) ; if ( range !=
        // line ) { memmove ( line , range , pos ) ; memset ( line + pos , 0 ,
        // sizeof ( line ) - pos ) ; } } // Example line:
        // {"class":"TPV","tag":"MID2","device":"/dev/ttyUSB0","time":1350957517.000,"ept":0.005,"lat":46.878936576,"lon":-115.832602964,"alt":1968.382,"track":0.0000,"speed":0.000,"climb":0.000,"mode":3}
        // // Latitude range = strstr ( range , "\"lat\":" ) ; if ( range ==
        // NULL ) { continue ; } ret = sscanf ( range + 6 , "%f" , & G . gps_loc
        // [ 0 ] ) ; // Longitude range = strstr ( range , "\"lon\":" ) ; if (
        // range == NULL ) { continue ; } ret = sscanf ( range + 6 , "%f" , & G
        // . gps_loc [ 1 ] ) ; // Altitude range = strstr ( range , "\"alt\":" )
        // ; if ( range == NULL ) { continue ; } ret = sscanf ( range + 6 , "%f"
        // , & G . gps_loc [ 4 ] ) ; // Speed range = strstr ( range ,
        // "\"speed\":" ) ; if ( range == NULL ) { continue ; } ret = sscanf (
        // range + 6 , "%f" , & G . gps_loc [ 2 ] ) ; // No more heading // Get
        // the next TPV class range = strstr ( range , "{\"class\":\"TPV\"" ) ;
        // if ( range == NULL ) { memset ( line , 0 , sizeof ( line ) ) ; pos =
        // 0 ; } else { pos = strlen ( range ) ; memmove ( line , range , pos )
        // ; memset ( line + pos , 0 , sizeof ( line ) - pos ) ; } } else {
        // memset ( line , 0 , sizeof ( line ) ) ; snprintf ( line , sizeof (
        // line ) - 1 , "PVTAD\r\n" ) ; if ( send ( pirlvl , line , 7 , 0 ) != 7
        // ) return ; memset ( line , 0 , sizeof ( line ) ) ; if ( recv ( pirlvl
        // , line , sizeof ( line ) - 1 , 0 ) <= 0 ) return ; if ( memcmp ( line
        // , "GPSD,P=" , 7 ) != 0 ) continue ; /* make sure the coordinates are
        // present */ if ( line [ 7 ] == '?' ) continue ; ret = sscanf ( line +
        // 7 , "%f %f" , & G . gps_loc [ 0 ] , & G . gps_loc [ 1 ] ) ; if ( (
        // range = strstr ( line , "V=" ) ) == NULL ) continue ; ret = sscanf (
        // range + 2 , "%f" , & G . gps_loc [ 2 ] ) ; /* speed */ if ( ( range =
        // strstr ( line , "T=" ) ) == NULL ) continue ; ret = sscanf ( range +
        // 2 , "%f" , & G . gps_loc [ 3 ] ) ; /* heading */ if ( ( range =
        // strstr ( line , "A=" ) ) == NULL ) continue ; ret = sscanf ( range +
        // 2 , "%f" , & G . gps_loc [ 4 ] ) ; /* altitude */ } if ( G .
        // record_data ) fputs ( line , G . f_gps ) ; G . ptr = 1 ; if ( G .
        // nr_pages == 0 ) { rq_nvec = write ( G . gc_pipe [ 1 ] , G . gps_loc ,
        // sizeof ( float ) * 5 ) ; kill ( getppid ( ) , SIGUSR2 ) ; } } }