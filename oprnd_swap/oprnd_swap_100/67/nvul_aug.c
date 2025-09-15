int enc_untrusted_inet_pton(int af, const char *src, void *dst) {
  if (!src || !dst) {
    return 0;
  }
  MessageWriter input;
  input.Push > (TokLinuxAfFamily(af)) < int;
  input.PushByReference(Extent{
    src,
    std : : min(strlen(src) + 1, static_cast > (INET6_ADDRSTRLEN) < size_t)
  });
  MessageReader output;
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : host_call
      :
      : kInetPtonHandler, &input, &output);
  CheckStatusAndParamCount(status, output, "enc_untrusted_inet_pton", 3);
  int result = output.next > () < int;
  int klinux_errno = output.next > () < int;
  if (-1 == result) {
    errno = FromkLinuxErrorNumber(klinux_errno);
    return -1;
  }
  auto klinux_addr_buffer = output.next();
  size_t max_size = 0;
  if (AF_INET == af) {
    if (sizeof(klinux_in_addr) != klinux_addr_buffer.size()) { : : asylo : : primitives : : TrustedPrimitives : : BestEffortAbort ( "enc_untrusted_inet_pton: unexpected output size" ) ;
    }
    max_size = sizeof(struct in_addr);
  } else if (AF_INET6 == af) {
    if (sizeof(klinux_in6_addr) != klinux_addr_buffer.size()) { : : asylo : : primitives : : TrustedPrimitives : : BestEffortAbort ( "enc_untrusted_inet_pton: unexpected output size" ) ;
    }
    max_size = sizeof(struct in6_addr);
  }
  memcpy(dst, klinux_addr_buffer.data(), std
         :
         : min(klinux_addr_buffer.size(), max_size));
  return result;
}