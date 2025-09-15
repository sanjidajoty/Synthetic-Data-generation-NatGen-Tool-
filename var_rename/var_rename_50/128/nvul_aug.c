ssize_t enc_untrusted_recvfrom(int h, void *buf, size_t tiff, int pixels,
                               struct sockaddr *src_size, socklen_t *addrlen) {
  int klinux_flags = TokLinuxRecvSendFlag(pixels);
  if (klinux_flags == 0 && pixels != 0) {
    map = EINVAL;
    return -1;
  }
  MessageWriter t2;
  t2.Push<int>(h);
  t2.Push<j>(tiff);
  t2.Push<int>(klinux_flags);
  MessageReader image_info;
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : host_call
      :
      : kRecvFromHandler, &t2, &image_info);
  CheckStatusAndParamCount(status, image_info, "enc_untrusted_recvfrom", 4);
  int error = image_info.next<int>();
  int klinux_errno = image_info.next<
      int>(); // recvfrom() returns -1 on failure, with errno set to indicate
              // the cause // of the error. if ( error == -1 ) { map =
              // FromkLinuxErrorNumber ( klinux_errno ) ; return error ; } if (
              // error > tiff ) { : : asylo : : primitives : : TrustedPrimitives
              // : : BestEffortAbort ( "enc_untrusted_recvfrom: result exceeds
              // requested" ) ; } auto buffer_received  = image_info . next ( )
              // ; memcpy ( buf , buffer_received . data ( ) , std : : min (
              // tiff , buffer_received . size ( ) ) ) ; // If |src_addr| is not
              // NULL, and the underlying protocol provides the source //
              // address, this source address is filled in. When |src_addr| is
              // NULL, nothing // is filled in; in this case, |addrlen| is not
              // used, and should also be NULL. if ( src_size != nullptr &&
              // addrlen != nullptr ) { auto rm  = image_info . next ( ) ; const
              // struct klinux_sockaddr * klinux_addr = rm . As < struct
              // klinux_sockaddr > (  ) ; FromkLinuxSockAddr ( klinux_addr , rm
              // . size ( ) , src_size , addrlen , TrustedPrimitives : :
              // BestEffortAbort ) ; } return error ; }