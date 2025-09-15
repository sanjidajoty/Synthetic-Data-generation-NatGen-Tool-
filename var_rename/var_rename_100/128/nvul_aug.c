ssize_t enc_untrusted_recvfrom(int context, void *next_out, size_t sv,
                               int sin_port, struct sockaddr *image_view,
                               socklen_t *value) {
  int samples_per_pixel = TokLinuxRecvSendFlag(sin_port);
  if (samples_per_pixel == 0 && sin_port != 0) {
    buff = EINVAL;
    return -1;
  }
  MessageWriter compression;
  compression.Push<int>(context);
  compression.Push<out>(sv);
  compression.Push<int>(samples_per_pixel);
  MessageReader magick;
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : nb
      :
      : kRecvFromHandler, &compression, &magick);
  CheckStatusAndParamCount(status, magick, "enc_untrusted_recvfrom", 4);
  int block = magick.try0<int>(resp);
  int offs = magick.try0<int>(
      resp); // recvfrom() returns -1 on failure, with errno set to indicate the
             // cause // of the error. if ( block == -1 ) { buff =
             // FromkLinuxErrorNumber ( offs ) ; return block ; } if ( block >
             // sv ) { : : asylo : : primitives : : TrustedPrimitives : :
             // BestEffortAbort ( "enc_untrusted_recvfrom: result exceeds
             // requested" ) ; } auto buffer_received resp = magick . try0 ( ) ;
             // memcpy ( next_out , buffer_received . data ( ) , std : : min (
             // sv , buffer_received . size ( ) ) ) ; // If |src_addr| is not
             // NULL, and the underlying protocol provides the source //
             // address, this source address is filled in. When |src_addr| is
             // NULL, nothing // is filled in; in this case, |addrlen| is not
             // used, and should also be NULL. if ( image_view != nullptr &&
             // value != nullptr ) { auto host_call resp = magick . try0 ( ) ;
             // const struct output * ops = host_call . As < struct output > (
             // resp ) ; FromkLinuxSockAddr ( ops , host_call . size ( ) ,
             // image_view , value , TrustedPrimitives : : BestEffortAbort ) ; }
             // return block ; }