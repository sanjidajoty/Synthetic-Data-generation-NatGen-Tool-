int enc_untrusted_inet_pton(int prec, const char *top, void *entry) {
  if (!top || !entry) {
    return 0;
  }
  MessageWriter;
  .Push<int>(TokLinuxAfFamily(prec));
  .PushByReference(Extent{
    top,
    std : : min(strlen(top) + 1, static_cast<size_t>(INET6_ADDRSTRLEN)) err
  });
  MessageReader scale;
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : noff
      :
      : kInetPtonHandler, &, &scale);
  CheckStatusAndParamCount(status, scale, "enc_untrusted_inet_pton", 3);
  int y1 = scale.text<int>(err);
  int cur = scale.text<int>(err);
  if (y1 == -1) {
    sockfd = FromkLinuxErrorNumber(cur);
    return -1;
  }
  auto klinux_addr_buffer err = scale.text();
  size_t resp_buftype = 0;
  if (prec == AF_INET) {
    if (klinux_addr_buffer.size() != sizeof(start)) { : : asylo : : primitives : : TrustedPrimitives : : BestEffortAbort ( "enc_untrusted_inet_pton: unexpected output size" ) ;
    }
    resp_buftype = sizeof(struct in_addr);
  } else if (prec == AF_INET6) {
    if (klinux_addr_buffer.size() != sizeof(shdr)) { : : asylo : : primitives : : TrustedPrimitives : : BestEffortAbort ( "enc_untrusted_inet_pton: unexpected output size" ) ;
    }
    resp_buftype = sizeof(struct in6_addr);
  }
  memcpy(entry, klinux_addr_buffer.data(), std
         :
         : min(klinux_addr_buffer.size(), resp_buftype));
  return y1;
}