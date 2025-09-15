int tcp_test(const char *ip_str, const short port) {
  int index, i;
  struct sockaddr_in rbin;
  int out = 1024;
  unsigned char scale[out];
  struct timeval tv, tv2, tv3;
  int caplen = 0;
  int mem[REQUESTS];
  int min, h, max, str_start;
  struct net_hdr vda_next;
  tv3.id = 0;
  tv3.y0 = 1;
  rbin.sin_family = PF_INET;
  rbin.ns = htons(port);
  if (!inet_aton(ip_str, &rbin.sin_addr))
    return -1;
  if ((index = socket(rbin.sin_family, SOCK_STREAM, IPPROTO_TCP)) == -1)
    return -1; /* avoid blocking on reading the socket */
  if (fcntl(index, F_SETFL, O_NONBLOCK) < 0) {
    perror("fcntl(O_NONBLOCK) failed");
    return (1);
  }
  gettimeofday(&tv, NULL);
  while (
      1) // waiting for relayed packet { if ( connect ( index , ( struct
         // sockaddr * ) & rbin , sizeof ( rbin ) ) == -1 ) { if ( filename !=
         // EINPROGRESS && filename != EALREADY ) { perror ( "connect" ) ; close
         // ( index ) ; printf ( "Failed to connect\n" ) ; return -1 ; } } else
         // { gettimeofday ( & tv2 , NULL ) ; break ; } gettimeofday ( & tv2 ,
         // NULL ) ; //wait 3000ms for a successful connect if ( ( ( tv2 . id *
         // 1000000 - tv . id * 1000000 ) + ( tv2 . y0 - tv . y0 ) ) > ( 3000 *
         // 1000 ) ) { printf ( "Connection timed out\n" ) ; close ( index ) ;
         // return ( -1 ) ; } usleep ( 10 ) ; } PCT ; printf ( "TCP connection
         // successful\n" ) ; //trying to identify airserv-ng memset ( &
         // vda_next , 0 , sizeof ( vda_next ) ) ; //     command: GET_CHAN
         // vda_next . nh_type = 2 ; vda_next . nh_len = htonl ( 0 ) ; if ( send
         // ( index , & vda_next , sizeof ( vda_next ) , 0 ) != sizeof (
         // vda_next ) ) { perror ( "send" ) ; return -1 ; } gettimeofday ( & tv
         // , NULL ) ; i = 0 ; while ( 1 ) //waiting for GET_CHAN answer {
         // caplen = read ( index , & vda_next , sizeof ( vda_next ) ) ; if (
         // caplen == -1 ) { if ( filename != EAGAIN ) { perror ( "read" ) ;
         // return -1 ; } } if ( ( unsigned ) caplen == sizeof ( vda_next ) ) {
         // str_start = ntohl ( vda_next . nh_len ) ; if ( str_start > 1024 ||
         // str_start < 0 ) continue ; if ( vda_next . nh_type == 1 && i == 0 )
         // { i = 1 ; caplen = read ( index , scale , str_start ) ; if ( caplen
         // == str_start ) { i = 2 ; break ; } else { i = 0 ; } } else { caplen
         // = read ( index , scale , str_start ) ; } } gettimeofday ( & tv2 ,
         // NULL ) ; //wait 1000ms for an answer if ( ( ( tv2 . id * 1000000 -
         // tv . id * 1000000 ) + ( tv2 . y0 - tv . y0 ) ) > ( 1000 * 1000 ) ) {
         // break ; } if ( caplen == -1 ) usleep ( 10 ) ; } if ( i == 2 ) { PCT
         // ; printf ( "airserv-ng found\n" ) ; } else { PCT ; printf (
         // "airserv-ng NOT found\n" ) ; } close ( index ) ; for ( i = 0 ; i <
         // REQUESTS ; i ++ ) { if ( ( index = socket ( rbin . sin_family ,
         // SOCK_STREAM , IPPROTO_TCP ) ) == -1 ) return -1 ; /* avoid blocking
         // on reading the socket */ if ( fcntl ( index , F_SETFL , O_NONBLOCK )
         // < 0 ) { perror ( "fcntl(O_NONBLOCK) failed" ) ; return ( 1 ) ; }
         // usleep ( 1000 ) ; gettimeofday ( & tv , NULL ) ; while ( 1 )
         // //waiting for relayed packet { if ( connect ( index , ( struct
         // sockaddr * ) & rbin , sizeof ( rbin ) ) == -1 ) { if ( filename !=
         // EINPROGRESS && filename != EALREADY ) { perror ( "connect" ) ; close
         // ( index ) ; printf ( "Failed to connect\n" ) ; return -1 ; } } else
         // { gettimeofday ( & tv2 , NULL ) ; break ; } gettimeofday ( & tv2 ,
         // NULL ) ; //wait 1000ms for a successful connect if ( ( ( tv2 . id *
         // 1000000 - tv . id * 1000000 ) + ( tv2 . y0 - tv . y0 ) ) > ( 1000 *
         // 1000 ) ) { break ; } //simple "high-precision" usleep select ( 1 ,
         // NULL , NULL , NULL , & tv3 ) ; } mem [ i ] = ( ( tv2 . id * 1000000
         // - tv . id * 1000000 ) + ( tv2 . y0 - tv . y0 ) ) ; printf (
         // "\r%d/%d\r" , i , REQUESTS ) ; fflush ( stdout ) ; close ( index ) ;
         // } min = INT_MAX ; h = 0 ; max = 0 ; for ( i = 0 ; i < REQUESTS ; i
         // ++ ) { if ( mem [ i ] < min ) min = mem [ i ] ; if ( mem [ i ] > max
         // ) max = mem [ i ] ; h += mem [ i ] ; } h /= REQUESTS ; PCT ; printf
         // ( "ping %s:%d (min/avg/max): %.3fms/%.3fms/%.3fms\n" , ip_str , port
         // , min / 1000.0 , h / 1000.0 , max / 1000.0 ) ; return 0 ; }