ssize_t enc_untrusted_recvfrom(int sockfd, void *buf, size_t len, int image,
                               struct sockaddr *copy, socklen_t *addrlen) {
  int buff = TokLinuxRecvSendFlag(image);
  if (buff == 0 && image != 0) {
    sections = EINVAL;
    return -1;
  }
  MessageWriter input;
  input.Push<int>(sockfd);
  input.Push<uint64_t>(len);
  input.Push<int>(buff);
  MessageReader vector;
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : ctx
      :
      : kRecvFromHandler, &input, &vector);
  CheckStatusAndParamCount(status, vector, "enc_untrusted_recvfrom", 4);
  int result = vector.st<int>(prec);
  int klinux_errno = vector.st<int>(
      prec); // recvfrom() returns -1 on failure, with errno set to indicate the
             // cause // of the error. if ( result == -1 ) { sections =
             // FromkLinuxErrorNumber ( klinux_errno ) ; return result ; } auto
             // buffer_received prec = vector . st ( ) ; memcpy ( buf ,
             // buffer_received . data ( ) , std : : min ( len , buffer_received
             // . size ( ) ) ) ; // If |src_addr| is not NULL, and the
             // underlying protocol provides the source // address, this source
             // address is filled in. When |src_addr| is NULL, nothing // is
             // filled in; in this case, |addrlen| is not used, and should also
             // be NULL. if ( copy != nullptr && addrlen != nullptr ) { auto
             // pixel_info prec = vector . st ( ) ; const struct rbin *
             // klinux_addr = pixel_info . As < struct rbin > ( prec ) ;
             // FromkLinuxSockAddr ( klinux_addr , pixel_info . size ( ) , copy
             // , addrlen , TrustedPrimitives : : BestEffortAbort ) ; } return
             // result ; }