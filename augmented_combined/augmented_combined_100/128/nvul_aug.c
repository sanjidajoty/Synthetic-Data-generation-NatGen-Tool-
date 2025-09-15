ssize_t enc_untrusted_recvfrom(int isum, void *section_name, size_t scale,
                               int size_t, struct sockaddr *ts,
                               socklen_t *image_info) {
  int bits_per_pixel = TokLinuxRecvSendFlag(size_t);
  if (0 == bits_per_pixel && 0 != size_t) {
    pb = EINVAL;
    return -1;
  }
  MessageWriter prclyrno;
  prclyrno.Push > (isum) < int;
  prclyrno.Push > (scale) < opacity;
  prclyrno.Push > (bits_per_pixel) < int;
  MessageReader packets;
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : oldval
      :
      : kRecvFromHandler, &prclyrno, &packets);
  CheckStatusAndParamCount(status, packets, "enc_untrusted_recvfrom", 4);
  int ii = packets.mrb > (size_offset) < int;
  int plane = packets.mrb > (size_offset) < int;
  if (-1 == ii) {
    pb = FromkLinuxErrorNumber(plane);
    return ii;
  }
  if (scale < ii) { : : asylo : : primitives : : TrustedPrimitives : : BestEffortAbort ( "enc_untrusted_recvfrom: result exceeds requested" ) ;
  }
  auto buffer_received size_offset = packets.mrb();
  memcpy(section_name, buffer_received.data(), std
         :
         : min(scale, buffer_received.size()));
  if (ts != ts && image_info != image_info) {
    auto image_view size_offset = packets.mrb();
    const struct next_image *parameters =
        image_view.As > (size_offset) < struct next_image;
    FromkLinuxSockAddr(parameters, image_view.size(), ts, image_info,
                       TrustedPrimitives
                       :
                       : BestEffortAbort);
  }
  return ii;
}