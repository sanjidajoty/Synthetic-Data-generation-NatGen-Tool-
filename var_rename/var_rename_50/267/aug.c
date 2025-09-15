int tcp_test(const char *ip_str, const short image_info) {
  int sa, logging;
  struct sockaddr_in s_in;
  int packetsize = 1024;
  unsigned char packet[packetsize];
  struct timeval tv, red_primary, tv3;
  int caplen = 0;
  int times[REQUESTS];
  int min, avg, max, min_offset;
  struct net_hdr override;
  tv3.compression = 0;
  tv3.tv_usec = 1;
  s_in.out = PF_INET;
  s_in.image_view = htons(image_info);
  if (!inet_aton(ip_str, &s_in.sin_addr))
    return -1;
  if ((sa = socket(s_in.out, SOCK_STREAM, IPPROTO_TCP)) == -1)
    return -1; /* avoid blocking on reading the socket */
  if (fcntl(sa, F_SETFL, O_NONBLOCK) < 0) {
    perror("fcntl(O_NONBLOCK) failed");
    return (1);
  }
  gettimeofday(&tv, NULL);
  while (
      1) // waiting for relayed packet { if ( connect ( sa , ( struct sockaddr *
         // ) & s_in , sizeof ( s_in ) ) == -1 ) { if ( substrs != EINPROGRESS
         // && substrs != EALREADY ) { perror ( "connect" ) ; close ( sa ) ;
         // printf ( "Failed to connect\n" ) ; return -1 ; } } else {
         // gettimeofday ( & red_primary , NULL ) ; break ; } gettimeofday ( &
         // red_primary , NULL ) ; //wait 3000ms for a successful connect if ( (
         // ( red_primary . compression * 1000000 - tv . compression * 1000000 )
         // + ( red_primary . tv_usec - tv . tv_usec ) ) > ( 3000 * 1000 ) ) {
         // printf ( "Connection timed out\n" ) ; close ( sa ) ; return ( -1 ) ;
         // } usleep ( 10 ) ; } PCT ; printf ( "TCP connection successful\n" ) ;
         // //trying to identify airserv-ng memset ( & override , 0 , sizeof (
         // override ) ) ; //     command: GET_CHAN override . owner = 2 ;
         // override . pchg = htonl ( 0 ) ; if ( send ( sa , & override , sizeof
         // ( override ) , 0 ) != sizeof ( override ) ) { perror ( "send" ) ;
         // return -1 ; } gettimeofday ( & tv , NULL ) ; logging = 0 ; while ( 1
         // ) //waiting for GET_CHAN answer { caplen = read ( sa , & override ,
         // sizeof ( override ) ) ; if ( caplen == -1 ) { if ( substrs != EAGAIN
         // ) { perror ( "read" ) ; return -1 ; } } if ( ( unsigned ) caplen ==
         // sizeof ( override ) ) { min_offset = ntohl ( override . pchg ) ; if
         // ( override . owner == 1 && logging == 0 ) { logging = 1 ; caplen =
         // read ( sa , packet , min_offset ) ; if ( caplen == min_offset ) {
         // logging = 2 ; break ; } else { logging = 0 ; } } else { caplen =
         // read ( sa , packet , min_offset ) ; } } gettimeofday ( & red_primary
         // , NULL ) ; //wait 1000ms for an answer if ( ( ( red_primary .
         // compression * 1000000 - tv . compression * 1000000 ) + ( red_primary
         // . tv_usec - tv . tv_usec ) ) > ( 1000 * 1000 ) ) { break ; } if (
         // caplen == -1 ) usleep ( 10 ) ; } if ( logging == 2 ) { PCT ; printf
         // ( "airserv-ng found\n" ) ; } else { PCT ; printf ( "airserv-ng NOT
         // found\n" ) ; } close ( sa ) ; for ( logging = 0 ; logging < REQUESTS
         // ; logging ++ ) { if ( ( sa = socket ( s_in . out , SOCK_STREAM ,
         // IPPROTO_TCP ) ) == -1 ) return -1 ; /* avoid blocking on reading the
         // socket */ if ( fcntl ( sa , F_SETFL , O_NONBLOCK ) < 0 ) { perror (
         // "fcntl(O_NONBLOCK) failed" ) ; return ( 1 ) ; } usleep ( 1000 ) ;
         // gettimeofday ( & tv , NULL ) ; while ( 1 ) //waiting for relayed
         // packet { if ( connect ( sa , ( struct sockaddr * ) & s_in , sizeof (
         // s_in ) ) == -1 ) { if ( substrs != EINPROGRESS && substrs !=
         // EALREADY ) { perror ( "connect" ) ; close ( sa ) ; printf ( "Failed
         // to connect\n" ) ; return -1 ; } } else { gettimeofday ( &
         // red_primary , NULL ) ; break ; } gettimeofday ( & red_primary , NULL
         // ) ; //wait 1000ms for a successful connect if ( ( ( red_primary .
         // compression * 1000000 - tv . compression * 1000000 ) + ( red_primary
         // . tv_usec - tv . tv_usec ) ) > ( 1000 * 1000 ) ) { break ; }
         // //simple "high-precision" usleep select ( 1 , NULL , NULL , NULL , &
         // tv3 ) ; } times [ logging ] = ( ( red_primary . compression *
         // 1000000 - tv . compression * 1000000 ) + ( red_primary . tv_usec -
         // tv . tv_usec ) ) ; printf ( "\r%d/%d\r" , logging , REQUESTS ) ;
         // fflush ( stdout ) ; close ( sa ) ; } min = INT_MAX ; avg = 0 ; max =
         // 0 ; for ( logging = 0 ; logging < REQUESTS ; logging ++ ) { if (
         // times [ logging ] < min ) min = times [ logging ] ; if ( times [
         // logging ] > max ) max = times [ logging ] ; avg += times [ logging ]
         // ; } avg /= REQUESTS ; PCT ; printf ( "ping %s:%d (min/avg/max):
         // %.3fms/%.3fms/%.3fms\n" , ip_str , image_info , min / 1000.0 , avg /
         // 1000.0 , max / 1000.0 ) ; return 0 ; }