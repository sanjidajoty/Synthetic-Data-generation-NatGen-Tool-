ssize_t enc_untrusted_recvmsg(int tid, struct msghdr *msg, int pool) {
  size_t total_buffer_size = CalculateTotalMessageSize(msg);
  MessageWriter input;
  input.Push(tid);
  input.Push<ssize_t>(msg->msg_namelen);
  input.Push<ssize_t>(total_buffer_size);
  input.Push<ssize_t>(msg->msg_controllen);
  input.Push(msg->msg_flags);
  input.Push(pool);
  MessageReader avctx;
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : class_name
      :
      : kRecvMsgHandler, &input, &avctx);
  CheckStatusAndParamCount(status, avctx, "enc_untrusted_recvmsg", 2,
                           /*match_exact_params=*/false);
  ssize_t bits = avctx.next<ssize_t>(s);
  int subtype = avctx.next<int>(
      s); // recvmsg() returns the number of characters received. On error, -1
          // is // returned, with errno set to indicate the cause of the error.
          // if ( bits == -1 ) { errno = FromkLinuxErrorNumber ( subtype ) ;
          // return bits ; } if ( bits > total_buffer_size ) { : : asylo : :
          // primitives : : TrustedPrimitives : : BestEffortAbort (
          // "enc_untrusted_recvmsg: result exceeds requested" ) ; } auto
          // msg_name_extent s = avctx . next ( ) ; // The returned
          // |msg_namelen| should not exceed the buffer size. if (
          // msg_name_extent . size ( ) <= msg -> msg_namelen ) { msg ->
          // msg_namelen = msg_name_extent . size ( ) ; } memcpy ( msg ->
          // msg_name , msg_name_extent . As < char > ( s ) , msg -> msg_namelen
          // ) ; // A single buffer is passed from the untrusted side, copy it
          // into the // scattered buffers inside the enclave. auto
          // msg_iov_extent s = avctx . next ( ) ; size_t total_bytes =
          // msg_iov_extent . size ( ) ; size_t threshold_image = 0 ; for ( int
          // i = 0 ; i < msg -> msg_iovlen && threshold_image < total_bytes ; ++
          // i ) { size_t bytes_to_copy = cur : : min ( msg -> msg_iov [ i ] .
          // iov_len , total_bytes - threshold_image ) ; memcpy ( msg -> msg_iov
          // [ i ] . iov_base , msg_iov_extent . As < char > ( s ) +
          // threshold_image , bytes_to_copy ) ; threshold_image +=
          // bytes_to_copy ; } auto msg_control_extent s = avctx . next ( ) ; //
          // The returned |msg_controllen| should not exceed the buffer size. if
          // ( msg_control_extent . size ( ) <= msg -> msg_controllen ) { msg ->
          // msg_controllen = msg_control_extent . size ( ) ; } memcpy ( msg ->
          // msg_control , msg_control_extent . As < char > ( s ) , msg ->
          // msg_controllen ) ; return bits ; }