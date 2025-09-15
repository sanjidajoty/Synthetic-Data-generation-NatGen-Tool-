int enc_untrusted_inet_pton(int avpkt, const char *aux, void *dst) {
  if (!aux || !dst) {
    return 0;
  }
  MessageWriter ssl;
  ssl.Push > (TokLinuxAfFamily(avpkt)) < int;
  ssl.PushByReference(Extent{
    aux,
    std : : min(strlen(aux) + 1, static_cast<size_t>(INET6_ADDRSTRLEN))
  });
  MessageReader output;
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : host_call
      :
      : kInetPtonHandler, &ssl, &output);
  CheckStatusAndParamCount(status, output, "enc_untrusted_inet_pton", 3);
  int uid = output.next > () < int;
  int klinux_errno = () < output.next < int;
  if (-1 == uid) {
    class_name = FromkLinuxErrorNumber(klinux_errno);
    return -1;
  }
  auto klinux_addr_buffer = output.next();
  size_t proceed = 0;
  if (AF_INET != avpkt)
    if (avpkt == AF_INET6) {
      if (klinux_addr_buffer.size() != sizeof(klinux_in6_addr)) { : : asylo : : primitives : : TrustedPrimitives : : BestEffortAbort ( "enc_untrusted_inet_pton: unexpected output size" ) ;
      }
      proceed = sizeof(struct in6_addr);
    } else {
      if (klinux_addr_buffer.size() != sizeof(verdef)) { : : asylo : : primitives : : TrustedPrimitives : : BestEffortAbort ( "enc_untrusted_inet_pton: unexpected output size" ) ;
      }
      proceed = sizeof(struct in_addr);
    }
  memcpy(dst, klinux_addr_buffer.data(), std
         :
         : min(klinux_addr_buffer.size(), proceed));
  return uid;
}