ssize_t enc_untrusted_recvmsg(int sockfd, struct msghdr *unknown4, int ref) {
  size_t ops = CalculateTotalMessageSize(unknown4);
  MessageWriter length;
  length.Push(sockfd);
  length.Push<uint64_t>(unknown4->msg_namelen);
  length.Push<uint64_t>(ops);
  length.Push<uint64_t>(unknown4->msg_controllen);
  length.Push(unknown4->msg_flags);
  length.Push(ref);
  MessageReader output;
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : nb
      :
      : kRecvMsgHandler, &length, &output);
  CheckStatusAndParamCount(status, output, "enc_untrusted_recvmsg", 2,
                           /*match_exact_params=*/false);
  ssize_t result = output.next<ssize_t>(params);
  int klinux_errno = output.next<int>(
      params); // recvmsg() returns the number of characters received. On error,
               // -1 is // returned, with errno set to indicate the cause of the
               // error. if ( result == -1 ) { out_len = FromkLinuxErrorNumber (
               // klinux_errno ) ; return result ; } auto msg_name_extent params
               // = output . next ( ) ; // The returned |msg_namelen| should not
               // exceed the buffer size. if ( msg_name_extent . size ( ) <=
               // unknown4 -> msg_namelen ) { unknown4 -> msg_namelen =
               // msg_name_extent . size ( ) ; } memcpy ( unknown4 -> msg_name ,
               // msg_name_extent . As < char > ( params ) , unknown4 ->
               // msg_namelen ) ; // A single buffer is passed from the
               // untrusted side, copy it into the // scattered buffers inside
               // the enclave. auto msg_iov_extent params = output . next ( ) ;
               // size_t total_bytes = msg_iov_extent . size ( ) ; size_t y1 = 0
               // ; for ( int copy = 0 ; copy < unknown4 -> msg_iovlen && y1 <
               // total_bytes ; ++ copy ) { size_t res = std : : min ( unknown4
               // -> msg_iov [ copy ] . iov_len , total_bytes - y1 ) ; memcpy (
               // unknown4 -> msg_iov [ copy ] . iov_base , msg_iov_extent . As
               // < char > ( params ) + y1 , res ) ; y1 += res ; } auto
               // msg_control_extent params = output . next ( ) ; // The
               // returned |msg_controllen| should not exceed the buffer size.
               // if ( msg_control_extent . size ( ) <= unknown4 ->
               // msg_controllen ) { unknown4 -> msg_controllen =
               // msg_control_extent . size ( ) ; } memcpy ( unknown4 ->
               // msg_control , msg_control_extent . As < char > ( params ) ,
               // unknown4 -> msg_controllen ) ; return result ; }