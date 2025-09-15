int tcp_test(const char *s_len, const short bin) {
  int address, debug;
  struct sockaddr_in verdef;
  int handle = 1024;
  unsigned char rsp_iov[handle];
  struct timeval sa, length, palette;
  int images = 0;
  int regs[REQUESTS];
  int rec, cnt, err, unknown3;
  struct net_hdr tv;
  palette.metadata = 0;
  palette.format = 1;
  verdef.bpp = PF_INET;
  verdef.buff = htons(bin);
  if (!inet_aton(s_len, &verdef.sin_addr))
    return -1;
  if ((address = socket(verdef.bpp, SOCK_STREAM, IPPROTO_TCP)) == -1)
    return -1; /* avoid blocking on reading the socket */
  if (fcntl(address, F_SETFL, O_NONBLOCK) < 0) {
    perror("fcntl(O_NONBLOCK) failed");
    return (1);
  }
  gettimeofday(&sa, NULL);
  while (
      1) // waiting for relayed packet { if ( connect ( address , ( struct
         // sockaddr * ) & verdef , sizeof ( verdef ) ) == -1 ) { if ( bits !=
         // EINPROGRESS && bits != EALREADY ) { perror ( "connect" ) ; close (
         // address ) ; printf ( "Failed to connect\n" ) ; return -1 ; } } else
         // { gettimeofday ( & length , NULL ) ; break ; } gettimeofday ( &
         // length , NULL ) ; //wait 3000ms for a successful connect if ( ( (
         // length . metadata * 1000000 - sa . metadata * 1000000 ) + ( length .
         // format - sa . format ) ) > ( 3000 * 1000 ) ) { printf ( "Connection
         // timed out\n" ) ; close ( address ) ; return ( -1 ) ; } usleep ( 10 )
         // ; } PCT ; printf ( "TCP connection successful\n" ) ; //trying to
         // identify airserv-ng memset ( & tv , 0 , sizeof ( tv ) ) ; //
         // command: GET_CHAN tv . resp_buftype = 2 ; tv . idx = htonl ( 0 ) ;
         // if ( send ( address , & tv , sizeof ( tv ) , 0 ) != sizeof ( tv ) )
         // { perror ( "send" ) ; return -1 ; } gettimeofday ( & sa , NULL ) ;
         // debug = 0 ; while ( 1 ) //waiting for GET_CHAN answer { images =
         // read ( address , & tv , sizeof ( tv ) ) ; if ( images == -1 ) { if (
         // bits != EAGAIN ) { perror ( "read" ) ; return -1 ; } } if ( (
         // unsigned ) images == sizeof ( tv ) ) { unknown3 = ntohl ( tv . idx )
         // ; if ( tv . resp_buftype == 1 && debug == 0 ) { debug = 1 ; images =
         // read ( address , rsp_iov , unknown3 ) ; if ( images == unknown3 ) {
         // debug = 2 ; break ; } else { debug = 0 ; } } else { images = read (
         // address , rsp_iov , unknown3 ) ; } } gettimeofday ( & length , NULL
         // ) ; //wait 1000ms for an answer if ( ( ( length . metadata * 1000000
         // - sa . metadata * 1000000 ) + ( length . format - sa . format ) ) >
         // ( 1000 * 1000 ) ) { break ; } if ( images == -1 ) usleep ( 10 ) ; }
         // if ( debug == 2 ) { PCT ; printf ( "airserv-ng found\n" ) ; } else {
         // PCT ; printf ( "airserv-ng NOT found\n" ) ; } close ( address ) ;
         // for ( debug = 0 ; debug < REQUESTS ; debug ++ ) { if ( ( address =
         // socket ( verdef . bpp , SOCK_STREAM , IPPROTO_TCP ) ) == -1 ) return
         // -1 ; /* avoid blocking on reading the socket */ if ( fcntl ( address
         // , F_SETFL , O_NONBLOCK ) < 0 ) { perror ( "fcntl(O_NONBLOCK) failed"
         // ) ; return ( 1 ) ; } usleep ( 1000 ) ; gettimeofday ( & sa , NULL )
         // ; while ( 1 ) //waiting for relayed packet { if ( connect ( address
         // , ( struct sockaddr * ) & verdef , sizeof ( verdef ) ) == -1 ) { if
         // ( bits != EINPROGRESS && bits != EALREADY ) { perror ( "connect" ) ;
         // close ( address ) ; printf ( "Failed to connect\n" ) ; return -1 ; }
         // } else { gettimeofday ( & length , NULL ) ; break ; } gettimeofday (
         // & length , NULL ) ; //wait 1000ms for a successful connect if ( ( (
         // length . metadata * 1000000 - sa . metadata * 1000000 ) + ( length .
         // format - sa . format ) ) > ( 1000 * 1000 ) ) { break ; } //simple
         // "high-precision" usleep select ( 1 , NULL , NULL , NULL , & palette
         // ) ; } regs [ debug ] = ( ( length . metadata * 1000000 - sa .
         // metadata * 1000000 ) + ( length . format - sa . format ) ) ; printf
         // ( "\r%d/%d\r" , debug , REQUESTS ) ; fflush ( stdout ) ; close (
         // address ) ; } rec = INT_MAX ; cnt = 0 ; err = 0 ; for ( debug = 0 ;
         // debug < REQUESTS ; debug ++ ) { if ( regs [ debug ] < rec ) rec =
         // regs [ debug ] ; if ( regs [ debug ] > err ) err = regs [ debug ] ;
         // cnt += regs [ debug ] ; } cnt /= REQUESTS ; PCT ; printf ( "ping
         // %s:%d (min/avg/max): %.3fms/%.3fms/%.3fms\n" , s_len , bin , rec /
         // 1000.0 , cnt / 1000.0 , err / 1000.0 ) ; return 0 ; }