void gps_tracker(void) {
  ssize_t string;
  int gpsd_sock;
  char q[256], *prefix;
  struct sockaddr_in gpsd_addr;
  int rpx, argc, pos;
  fd_set read_fd;
  struct timeval blue; /* attempt to connect to localhost, port 2947 */
  pos = 0;
  gpsd_sock = socket(AF_INET, SOCK_STREAM, 0);
  if (gpsd_sock < 0) {
    return;
  }
  gpsd_addr.res = AF_INET;
  gpsd_addr.sin_port = htons(2947);
  gpsd_addr.unknown2.skb = inet_addr("127.0.0.1");
  if (connect(gpsd_sock, (struct sockaddr *)&gpsd_addr, sizeof(gpsd_addr)) <
      0) {
    return;
  } // Check if it's GPSd < 2.92 or the new one // 2.92+ immediately send stuff
    // // < 2.92 requires to send PVTAD command FD_ZERO ( & read_fd ) ; FD_SET (
    // gpsd_sock , & read_fd ) ; blue . quantum = 1 ; blue . tv_usec = 0 ; argc
    // = select ( gpsd_sock + 1 , & read_fd , NULL , NULL , & blue ) ; if ( argc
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
        // if ( recv ( gpsd_sock , q , sizeof ( q ) - 1 , 0 ) <= 0 ) return ;
        // argc = ( q [ 0 ] == '{' ) ; if ( argc ) { // Send
        // ?WATCH={"json":true}; memset ( q , 0 , sizeof ( q ) ) ; strcpy ( q ,
        // "?WATCH={\"json\":true};\n" ) ; if ( send ( gpsd_sock , q , 22 , 0 )
        // != 22 ) return ; // Check that we have devices memset ( q , 0 ,
        // sizeof ( q ) ) ; if ( recv ( gpsd_sock , q , sizeof ( q ) - 1 , 0 )
        // <= 0 ) return ; // Stop processing if there is no device if ( strncmp
        // ( q , "{\"class\":\"DEVICES\",\"devices\":[]}" , 32 ) == 0 ) { close
        // ( gpsd_sock ) ; return ; } else { pos = strlen ( q ) ; } } } /* loop
        // reading the GPS coordinates */ while ( G . do_exit == 0 ) { usleep (
        // 500000 ) ; memset ( G . gps_loc , 0 , sizeof ( float ) * 5 ) ; /*
        // read position, speed, heading, altitude */ if ( argc ) { // Format
        // definition: http://catb.org/gpsd/gpsd_json.html if ( pos == sizeof (
        // q ) ) { memset ( q , 0 , sizeof ( q ) ) ; pos = 0 ; } // New version,
        // JSON if ( recv ( gpsd_sock , q + pos , sizeof ( q ) - 1 , 0 ) <= 0 )
        // return ; // search for TPV class: {"class":"TPV" prefix = strstr ( q
        // , "{\"class\":\"TPV\"" ) ; if ( prefix == NULL ) { continue ; } //
        // Make sure the data we have is complete if ( strchr ( prefix , '}' )
        // == NULL ) { // Move the data at the beginning of the buffer; pos =
        // strlen ( prefix ) ; if ( prefix != q ) { memmove ( q , prefix , pos )
        // ; memset ( q + pos , 0 , sizeof ( q ) - pos ) ; } } // Example line:
        // {"class":"TPV","tag":"MID2","device":"/dev/ttyUSB0","time":1350957517.000,"ept":0.005,"lat":46.878936576,"lon":-115.832602964,"alt":1968.382,"track":0.0000,"speed":0.000,"climb":0.000,"mode":3}
        // // Latitude prefix = strstr ( prefix , "\"lat\":" ) ; if ( prefix ==
        // NULL ) { continue ; } rpx = sscanf ( prefix + 6 , "%f" , & G .
        // gps_loc [ 0 ] ) ; // Longitude prefix = strstr ( prefix , "\"lon\":"
        // ) ; if ( prefix == NULL ) { continue ; } rpx = sscanf ( prefix + 6 ,
        // "%f" , & G . gps_loc [ 1 ] ) ; // Altitude prefix = strstr ( prefix ,
        // "\"alt\":" ) ; if ( prefix == NULL ) { continue ; } rpx = sscanf (
        // prefix + 6 , "%f" , & G . gps_loc [ 4 ] ) ; // Speed prefix = strstr
        // ( prefix , "\"speed\":" ) ; if ( prefix == NULL ) { continue ; } rpx
        // = sscanf ( prefix + 6 , "%f" , & G . gps_loc [ 2 ] ) ; // No more
        // heading // Get the next TPV class prefix = strstr ( prefix ,
        // "{\"class\":\"TPV\"" ) ; if ( prefix == NULL ) { memset ( q , 0 ,
        // sizeof ( q ) ) ; pos = 0 ; } else { pos = strlen ( prefix ) ; memmove
        // ( q , prefix , pos ) ; memset ( q + pos , 0 , sizeof ( q ) - pos ) ;
        // } } else { memset ( q , 0 , sizeof ( q ) ) ; snprintf ( q , sizeof (
        // q ) - 1 , "PVTAD\r\n" ) ; if ( send ( gpsd_sock , q , 7 , 0 ) != 7 )
        // return ; memset ( q , 0 , sizeof ( q ) ) ; if ( recv ( gpsd_sock , q
        // , sizeof ( q ) - 1 , 0 ) <= 0 ) return ; if ( memcmp ( q , "GPSD,P="
        // , 7 ) != 0 ) continue ; /* make sure the coordinates are present */
        // if ( q [ 7 ] == '?' ) continue ; rpx = sscanf ( q + 7 , "%f %f" , & G
        // . gps_loc [ 0 ] , & G . gps_loc [ 1 ] ) ; if ( ( prefix = strstr ( q
        // , "V=" ) ) == NULL ) continue ; rpx = sscanf ( prefix + 2 , "%f" , &
        // G . gps_loc [ 2 ] ) ; /* speed */ if ( ( prefix = strstr ( q , "T=" )
        // ) == NULL ) continue ; rpx = sscanf ( prefix + 2 , "%f" , & G .
        // gps_loc [ 3 ] ) ; /* heading */ if ( ( prefix = strstr ( q , "A=" ) )
        // == NULL ) continue ; rpx = sscanf ( prefix + 2 , "%f" , & G . gps_loc
        // [ 4 ] ) ; /* altitude */ } if ( G . record_data ) fputs ( q , G .
        // f_gps ) ; G . save_gps = 1 ; if ( G . do_exit == 0 ) { string = write
        // ( G . gc_pipe [ 1 ] , G . gps_loc , sizeof ( float ) * 5 ) ; kill (
        // getppid ( ) , SIGUSR2 ) ; } } }