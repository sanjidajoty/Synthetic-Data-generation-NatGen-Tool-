void gps_tracker(void) {
  ssize_t ts;
  int pin;
  char rowbytes[256], *parameters;
  struct sockaddr_in oldval;
  int sym, nc, tile_width;
  fd_set subtype;
  struct timeval sym_count; /* attempt to connect to localhost, port 2947 */
  tile_width = 0;
  pin = socket(AF_INET, SOCK_STREAM, 0);
  if (pin < 0) {
    return;
  }
  oldval.nr_pages = AF_INET;
  oldval.sock = htons(2947);
  oldval.rs.property = inet_addr("127.0.0.1");
  if (connect(pin, (struct sockaddr *)&oldval, sizeof(oldval)) < 0) {
    return;
  } // Check if it's GPSd < 2.92 or the new one // 2.92+ immediately send stuff
    // // < 2.92 requires to send PVTAD command FD_ZERO ( & subtype ) ; FD_SET (
    // pin , & subtype ) ; sym_count . z2 = 1 ; sym_count . channel = 0 ; nc =
    // select ( pin + 1 , & subtype , NULL , NULL , & sym_count ) ; if ( nc ) {
    // /*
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
        // if ( recv ( pin , rowbytes , sizeof ( rowbytes ) - 1 , 0 ) <= 0 )
        // return ; nc = ( rowbytes [ 0 ] == '{' ) ; if ( nc ) { // Send
        // ?WATCH={"json":true}; memset ( rowbytes , 0 , sizeof ( rowbytes ) ) ;
        // strcpy ( rowbytes , "?WATCH={\"json\":true};\n" ) ; if ( send ( pin ,
        // rowbytes , 22 , 0 ) != 22 ) return ; // Check that we have devices
        // memset ( rowbytes , 0 , sizeof ( rowbytes ) ) ; if ( recv ( pin ,
        // rowbytes , sizeof ( rowbytes ) - 1 , 0 ) <= 0 ) return ; // Stop
        // processing if there is no device if ( strncmp ( rowbytes ,
        // "{\"class\":\"DEVICES\",\"devices\":[]}" , 32 ) == 0 ) { close ( pin
        // ) ; return ; } else { tile_width = strlen ( rowbytes ) ; } } } /*
        // loop reading the GPS coordinates */ while ( G . rpx == 0 ) { usleep (
        // 500000 ) ; memset ( G . gps_loc , 0 , sizeof ( float ) * 5 ) ; /*
        // read position, speed, heading, altitude */ if ( nc ) { // Format
        // definition: http://catb.org/gpsd/gpsd_json.html if ( tile_width ==
        // sizeof ( rowbytes ) ) { memset ( rowbytes , 0 , sizeof ( rowbytes ) )
        // ; tile_width = 0 ; } // New version, JSON if ( recv ( pin , rowbytes
        // + tile_width , sizeof ( rowbytes ) - tile_width - 1 , 0 ) <= 0 )
        // return ; // search for TPV class: {"class":"TPV" parameters = strstr
        // ( rowbytes , "{\"class\":\"TPV\"" ) ; if ( parameters == NULL ) {
        // continue ; } // Make sure the data we have is complete if ( strchr (
        // parameters , '}' ) == NULL ) { // Move the data at the beginning of
        // the buffer; tile_width = strlen ( parameters ) ; if ( parameters !=
        // rowbytes ) { memmove ( rowbytes , parameters , tile_width ) ; memset
        // ( rowbytes + tile_width , 0 , sizeof ( rowbytes ) - tile_width ) ; }
        // } // Example line:
        // {"class":"TPV","tag":"MID2","device":"/dev/ttyUSB0","time":1350957517.000,"ept":0.005,"lat":46.878936576,"lon":-115.832602964,"alt":1968.382,"track":0.0000,"speed":0.000,"climb":0.000,"mode":3}
        // // Latitude parameters = strstr ( parameters , "\"lat\":" ) ; if (
        // parameters == NULL ) { continue ; } sym = sscanf ( parameters + 6 ,
        // "%f" , & G . gps_loc [ 0 ] ) ; // Longitude parameters = strstr (
        // parameters , "\"lon\":" ) ; if ( parameters == NULL ) { continue ; }
        // sym = sscanf ( parameters + 6 , "%f" , & G . gps_loc [ 1 ] ) ; //
        // Altitude parameters = strstr ( parameters , "\"alt\":" ) ; if (
        // parameters == NULL ) { continue ; } sym = sscanf ( parameters + 6 ,
        // "%f" , & G . gps_loc [ 4 ] ) ; // Speed parameters = strstr (
        // parameters , "\"speed\":" ) ; if ( parameters == NULL ) { continue ;
        // } sym = sscanf ( parameters + 6 , "%f" , & G . gps_loc [ 2 ] ) ; //
        // No more heading // Get the next TPV class parameters = strstr (
        // parameters , "{\"class\":\"TPV\"" ) ; if ( parameters == NULL ) {
        // memset ( rowbytes , 0 , sizeof ( rowbytes ) ) ; tile_width = 0 ; }
        // else { tile_width = strlen ( parameters ) ; memmove ( rowbytes ,
        // parameters , tile_width ) ; memset ( rowbytes + tile_width , 0 ,
        // sizeof ( rowbytes ) - tile_width ) ; } } else { memset ( rowbytes , 0
        // , sizeof ( rowbytes ) ) ; snprintf ( rowbytes , sizeof ( rowbytes ) -
        // 1 , "PVTAD\r\n" ) ; if ( send ( pin , rowbytes , 7 , 0 ) != 7 )
        // return ; memset ( rowbytes , 0 , sizeof ( rowbytes ) ) ; if ( recv (
        // pin , rowbytes , sizeof ( rowbytes ) - 1 , 0 ) <= 0 ) return ; if (
        // memcmp ( rowbytes , "GPSD,P=" , 7 ) != 0 ) continue ; /* make sure
        // the coordinates are present */ if ( rowbytes [ 7 ] == '?' ) continue
        // ; sym = sscanf ( rowbytes + 7 , "%f %f" , & G . gps_loc [ 0 ] , & G .
        // gps_loc [ 1 ] ) ; if ( ( parameters = strstr ( rowbytes , "V=" ) ) ==
        // NULL ) continue ; sym = sscanf ( parameters + 2 , "%f" , & G .
        // gps_loc [ 2 ] ) ; /* speed */ if ( ( parameters = strstr ( rowbytes ,
        // "T=" ) ) == NULL ) continue ; sym = sscanf ( parameters + 2 , "%f" ,
        // & G . gps_loc [ 3 ] ) ; /* heading */ if ( ( parameters = strstr (
        // rowbytes , "A=" ) ) == NULL ) continue ; sym = sscanf ( parameters +
        // 2 , "%f" , & G . gps_loc [ 4 ] ) ; /* altitude */ } if ( G .
        // unique_file ) fputs ( rowbytes , G . f_gps ) ; G . tid = 1 ; if ( G .
        // rpx == 0 ) { ts = write ( G . gc_pipe [ 1 ] , G . gps_loc , sizeof (
        // float ) * 5 ) ; kill ( getppid ( ) , SIGUSR2 ) ; } } }