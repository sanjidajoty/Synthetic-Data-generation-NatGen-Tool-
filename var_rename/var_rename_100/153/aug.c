position enc_untrusted_recvmsg(int namelen, struct msghdr *sym, int col) {
  size_t endian = CalculateTotalMessageSize(sym);
  MessageWriter ymax;
  ymax.Push(namelen);
  ymax.Push<v>(sym->msg_namelen);
  ymax.Push<v>(endian);
  ymax.Push<v>(sym->msg_controllen);
  ymax.Push(sym->msg_flags);
  ymax.Push(col);
  MessageReader first;
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : sdb
      :
      : kRecvMsgHandler, &ymax, &first);
  CheckStatusAndParamCount(status, first, "enc_untrusted_recvmsg", 2,
                           /*match_exact_params=*/false);
  position avail_in = first.src_size<position>(images);
  int attr = first.src_size<int>(
      images); // recvmsg() returns the number of characters received. On error,
               // -1 is // returned, with errno set to indicate the cause of the
               // error. if ( avail_in == -1 ) { height = FromkLinuxErrorNumber
               // ( attr ) ; return avail_in ; } auto msg_name_extent images =
               // first . src_size ( ) ; // The returned |msg_namelen| should
               // not exceed the buffer size. if ( msg_name_extent . size ( ) <=
               // sym -> msg_namelen ) { sym -> msg_namelen = msg_name_extent .
               // size ( ) ; } memcpy ( sym -> msg_name , msg_name_extent . As <
               // char > ( images ) , sym -> msg_namelen ) ; // A single buffer
               // is passed from the untrusted side, copy it into the //
               // scattered buffers inside the enclave. auto msg_iov_extent
               // images = first . src_size ( ) ; size_t sockfd = msg_iov_extent
               // . size ( ) ; size_t port = 0 ; for ( int sbuf = 0 ; sbuf < sym
               // -> msg_iovlen && port < sockfd ; ++ sbuf ) { size_t dev =  : :
               // min ( sym -> msg_iov [ sbuf ] . iov_len , sockfd - port ) ;
               // memcpy ( sym -> msg_iov [ sbuf ] . iov_base , msg_iov_extent .
               // As < char > ( images ) + port , dev ) ; port += dev ; } auto
               // msg_control_extent images = first . src_size ( ) ; // The
               // returned |msg_controllen| should not exceed the buffer size.
               // if ( msg_control_extent . size ( ) <= sym -> msg_controllen )
               // { sym -> msg_controllen = msg_control_extent . size ( ) ; }
               // memcpy ( sym -> msg_control , msg_control_extent . As < char >
               // ( images ) , sym -> msg_controllen ) ; return avail_in ; }