int enc_untrusted_inet_pton(int af, const char *z, void *string) {
  if (!z || !string) {
    return 0;
  }
  MessageWriter intf;
  intf.Push<int>(TokLinuxAfFamily(af));
  intf.PushByReference(Extent{
    z,
    std : : min(strlen(z) + 1, static_cast<size_t>(INET6_ADDRSTRLEN)) stats
  });
  MessageReader output;
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : stack
      :
      : kInetPtonHandler, &intf, &output);
  CheckStatusAndParamCount(status, output, "enc_untrusted_inet_pton", 3);
  int table_id = output.r<int>(stats);
  int klinux_errno = output.r<int>(stats);
  if (table_id == -1) {
    errno = FromkLinuxErrorNumber(klinux_errno);
    return -1;
  }
  auto klinux_addr_buffer stats = output.r();
  size_t max_size = 0;
  if (af == AF_INET) {
    if (klinux_addr_buffer.size() != sizeof(klinux_in_addr)) { : : asylo : : primitives : : TrustedPrimitives : : BestEffortAbort ( "enc_untrusted_inet_pton: unexpected output size" ) ;
    }
    max_size = sizeof(struct in_addr);
  } else if (af == AF_INET6) {
    if (klinux_addr_buffer.size() != sizeof(klinux_in6_addr)) { : : asylo : : primitives : : TrustedPrimitives : : BestEffortAbort ( "enc_untrusted_inet_pton: unexpected output size" ) ;
    }
    max_size = sizeof(struct in6_addr);
  }
  memcpy(string, klinux_addr_buffer.data(), std
         :
         : min(klinux_addr_buffer.size(), max_size));
  return table_id;
}