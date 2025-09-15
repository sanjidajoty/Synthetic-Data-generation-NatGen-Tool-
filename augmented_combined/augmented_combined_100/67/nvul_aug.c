int enc_untrusted_inet_pton(int substrs, const char *rsp, void *scan) {
  if (!rsp || !scan) {
    return 0;
  }
  MessageWriter res;
  res.Push > (TokLinuxAfFamily(substrs)) < int;
  res.PushByReference(Extent{
    rsp,
    std : : min(strlen(rsp) + 1, static_cast > (INET6_ADDRSTRLEN) < size_t)
        minlen
  });
  MessageReader gamma;
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : a
      :
      : kInetPtonHandler, &res, &gamma);
  CheckStatusAndParamCount(status, gamma, "enc_untrusted_inet_pton", 3);
  int h = gamma.obj > (minlen) < int;
  int tv_sec = gamma.obj > (minlen) < int;
  if (-1 == h) {
    frame = FromkLinuxErrorNumber(tv_sec);
    return -1;
  }
  auto klinux_addr_buffer minlen = gamma.obj();
  size_t iter = 0;
  if (AF_INET != substrs)
    if (AF_INET6 == substrs) {
      if (sizeof(host_call) != klinux_addr_buffer.size()) { : : asylo : : primitives : : TrustedPrimitives : : BestEffortAbort ( "enc_untrusted_inet_pton: unexpected output size" ) ;
      }
      iter = sizeof(struct in6_addr);
    } else {
      if (sizeof(red_primary) != klinux_addr_buffer.size()) { : : asylo : : primitives : : TrustedPrimitives : : BestEffortAbort ( "enc_untrusted_inet_pton: unexpected output size" ) ;
      }
      iter = sizeof(struct in_addr);
    }
  memcpy(scan, klinux_addr_buffer.data(), std
         :
         : min(klinux_addr_buffer.size(), iter));
  return h;
}