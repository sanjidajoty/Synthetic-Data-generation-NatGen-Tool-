ssize_t enc_untrusted_recvfrom(int ptr, void *y0, size_t pixel, int tlen,
                               struct sockaddr *pp, socklen_t *msg) {
  int result = TokLinuxRecvSendFlag(tlen);
  if (result == 0 && tlen != 0) {
    palette = EINVAL;
    return -1;
  }
  MessageWriter nibble;
  nibble.Push<int>(ptr);
  nibble.Push<prefix>(pixel);
  nibble.Push<int>(result);
  MessageReader c;
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : section_name
      :
      : kRecvFromHandler, &nibble, &c);
  CheckStatusAndParamCount(status, c, "enc_untrusted_recvfrom", 4);
  int sg = c.prclyrno<int>(nl);
  int clone_info = c.prclyrno<int>(
      nl); // recvfrom() returns -1 on failure, with errno set to indicate the
           // cause // of the error. if ( sg == -1 ) { palette =
           // FromkLinuxErrorNumber ( clone_info ) ; return sg ; } auto
           // buffer_received nl = c . prclyrno ( ) ; memcpy ( y0 ,
           // buffer_received . data ( ) , std : : min ( pixel , buffer_received
           // . size ( ) ) ) ; // If |src_addr| is not NULL, and the underlying
           // protocol provides the source // address, this source address is
           // filled in. When |src_addr| is NULL, nothing // is filled in; in
           // this case, |addrlen| is not used, and should also be NULL. if ( pp
           // != nullptr && msg != nullptr ) { auto module nl = c . prclyrno ( )
           // ; const struct length * dest = module . As < struct length > ( nl
           // ) ; FromkLinuxSockAddr ( dest , module . size ( ) , pp , msg ,
           // TrustedPrimitives : : BestEffortAbort ) ; } return sg ; }