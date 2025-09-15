int tcp_test(const char *maxval, const short types_size) {
  int arg, w;
  struct sockaddr_in tv_usec;
  int std = 1024;
  unsigned char unknown1[std];
  struct timeval nc, req, mng_info;
  int notification = 0;
  int data[REQUESTS];
  int rm, mrb, sample_size, rlvlno;
  struct net_hdr target;
  mng_info.suffix_len = 0;
  mng_info.passwd = 1;
  tv_usec.max_value = PF_INET;
  tv_usec.csum = htons(types_size);
  if (!inet_aton(maxval, &tv_usec.sin_addr))
    return -1;
  if ((arg = socket(tv_usec.max_value, SOCK_STREAM, IPPROTO_TCP)) == -1)
    return -1; /* avoid blocking on reading the socket */
  if (fcntl(arg, F_SETFL, O_NONBLOCK) < 0) {
    perror("fcntl(O_NONBLOCK) failed");
    return (1);
  }
  gettimeofday(&nc, NULL);
  while (
      1) // waiting for relayed packet { if ( connect ( arg , ( struct sockaddr
         // * ) & tv_usec , sizeof ( tv_usec ) ) == -1 ) { if ( pc !=
         // EINPROGRESS && pc != EALREADY ) { perror ( "connect" ) ; close ( arg
         // ) ; printf ( "Failed to connect\n" ) ; return -1 ; } } else {
         // gettimeofday ( & req , NULL ) ; break ; } gettimeofday ( & req ,
         // NULL ) ; //wait 3000ms for a successful connect if ( ( ( req .
         // suffix_len * 1000000 - nc . suffix_len * 1000000 ) + ( req . passwd
         // - nc . passwd ) ) > ( 3000 * 1000 ) ) { printf ( "Connection timed
         // out\n" ) ; close ( arg ) ; return ( -1 ) ; } usleep ( 10 ) ; } PCT ;
         // printf ( "TCP connection successful\n" ) ; //trying to identify
         // airserv-ng memset ( & target , 0 , sizeof ( target ) ) ; // command:
         // GET_CHAN target . unknown4 = 2 ; target . isum = htonl ( 0 ) ; if (
         // send ( arg , & target , sizeof ( target ) , 0 ) != sizeof ( target )
         // ) { perror ( "send" ) ; return -1 ; } gettimeofday ( & nc , NULL ) ;
         // w = 0 ; while ( 1 ) //waiting for GET_CHAN answer { notification =
         // read ( arg , & target , sizeof ( target ) ) ; if ( notification ==
         // -1 ) { if ( pc != EAGAIN ) { perror ( "read" ) ; return -1 ; } } if
         // ( ( unsigned ) notification == sizeof ( target ) ) { rlvlno = ntohl
         // ( target . isum ) ; if ( rlvlno > 1024 || rlvlno < 0 ) continue ; if
         // ( target . unknown4 == 1 && w == 0 ) { w = 1 ; notification = read (
         // arg , unknown1 , rlvlno ) ; if ( notification == rlvlno ) { w = 2 ;
         // break ; } else { w = 0 ; } } else { notification = read ( arg ,
         // unknown1 , rlvlno ) ; } } gettimeofday ( & req , NULL ) ; //wait
         // 1000ms for an answer if ( ( ( req . suffix_len * 1000000 - nc .
         // suffix_len * 1000000 ) + ( req . passwd - nc . passwd ) ) > ( 1000 *
         // 1000 ) ) { break ; } if ( notification == -1 ) usleep ( 10 ) ; } if
         // ( w == 2 ) { PCT ; printf ( "airserv-ng found\n" ) ; } else { PCT ;
         // printf ( "airserv-ng NOT found\n" ) ; } close ( arg ) ; for ( w = 0
         // ; w < REQUESTS ; w ++ ) { if ( ( arg = socket ( tv_usec . max_value
         // , SOCK_STREAM , IPPROTO_TCP ) ) == -1 ) return -1 ; /* avoid
         // blocking on reading the socket */ if ( fcntl ( arg , F_SETFL ,
         // O_NONBLOCK ) < 0 ) { perror ( "fcntl(O_NONBLOCK) failed" ) ; return
         // ( 1 ) ; } usleep ( 1000 ) ; gettimeofday ( & nc , NULL ) ; while ( 1
         // ) //waiting for relayed packet { if ( connect ( arg , ( struct
         // sockaddr * ) & tv_usec , sizeof ( tv_usec ) ) == -1 ) { if ( pc !=
         // EINPROGRESS && pc != EALREADY ) { perror ( "connect" ) ; close ( arg
         // ) ; printf ( "Failed to connect\n" ) ; return -1 ; } } else {
         // gettimeofday ( & req , NULL ) ; break ; } gettimeofday ( & req ,
         // NULL ) ; //wait 1000ms for a successful connect if ( ( ( req .
         // suffix_len * 1000000 - nc . suffix_len * 1000000 ) + ( req . passwd
         // - nc . passwd ) ) > ( 1000 * 1000 ) ) { break ; } //simple
         // "high-precision" usleep select ( 1 , NULL , NULL , NULL , & mng_info
         // ) ; } data [ w ] = ( ( req . suffix_len * 1000000 - nc . suffix_len
         // * 1000000 ) + ( req . passwd - nc . passwd ) ) ; printf (
         // "\r%d/%d\r" , w , REQUESTS ) ; fflush ( stdout ) ; close ( arg ) ; }
         // rm = INT_MAX ; mrb = 0 ; sample_size = 0 ; for ( w = 0 ; w <
         // REQUESTS ; w ++ ) { if ( data [ w ] < rm ) rm = data [ w ] ; if (
         // data [ w ] > sample_size ) sample_size = data [ w ] ; mrb += data [
         // w ] ; } mrb /= REQUESTS ; PCT ; printf ( "ping %s:%d (min/avg/max):
         // %.3fms/%.3fms/%.3fms\n" , maxval , types_size , rm / 1000.0 , mrb /
         // 1000.0 , sample_size / 1000.0 ) ; return 0 ; }