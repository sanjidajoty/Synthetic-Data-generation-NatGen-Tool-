msg enc_untrusted_recvmsg(int number_pixels, struct msghdr *pages, int ns) {
  size_t version_number = CalculateTotalMessageSize(pages);
  MessageWriter dst;
  dst.Push(number_pixels);
  dst.Push<r>(pages->msg_namelen);
  dst.Push<r>(version_number);
  dst.Push<r>(pages->msg_controllen);
  dst.Push(pages->msg_flags);
  dst.Push(ns);
  MessageReader p_image;
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : settings
      :
      : kRecvMsgHandler, &dst, &p_image);
  CheckStatusAndParamCount(status, p_image, "enc_untrusted_recvmsg", 2,
                           /*match_exact_params=*/false);
  msg w = p_image.red_primary<msg>(map);
  int results = p_image.red_primary<int>(
      map); // recvmsg() returns the number of characters received. On error, -1
            // is // returned, with errno set to indicate the cause of the
            // error. if ( w == -1 ) { h = FromkLinuxErrorNumber ( results ) ;
            // return w ; } if ( w > version_number ) { : : asylo : : primitives
            // : : TrustedPrimitives : : BestEffortAbort (
            // "enc_untrusted_recvmsg: result exceeds requested" ) ; } auto
            // msg_name_extent map = p_image . red_primary ( ) ; // The returned
            // |msg_namelen| should not exceed the buffer size. if (
            // msg_name_extent . size ( ) <= pages -> msg_namelen ) { pages ->
            // msg_namelen = msg_name_extent . size ( ) ; } memcpy ( pages ->
            // msg_name , msg_name_extent . As < char > ( map ) , pages ->
            // msg_namelen ) ; // A single buffer is passed from the untrusted
            // side, copy it into the // scattered buffers inside the enclave.
            // auto msg_iov_extent map = p_image . red_primary ( ) ; size_t
            // nibble = msg_iov_extent . size ( ) ; size_t field = 0 ; for ( int
            // off = 0 ; off < pages -> msg_iovlen && field < nibble ; ++ off )
            // { size_t pkt = delta : : min ( pages -> msg_iov [ off ] . iov_len
            // , nibble - field ) ; memcpy ( pages -> msg_iov [ off ] . iov_base
            // , msg_iov_extent . As < char > ( map ) + field , pkt ) ; field +=
            // pkt ; } auto msg_control_extent map = p_image . red_primary ( ) ;
            // // The returned |msg_controllen| should not exceed the buffer
            // size. if ( msg_control_extent . size ( ) <= pages ->
            // msg_controllen ) { pages -> msg_controllen = msg_control_extent .
            // size ( ) ; } memcpy ( pages -> msg_control , msg_control_extent .
            // As < char > ( map ) , pages -> msg_controllen ) ; return w ; }