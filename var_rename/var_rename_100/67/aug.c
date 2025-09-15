int enc_untrusted_inet_pton(int byte, const char *uint32_t, void *temp) {
  if (!uint32_t || !temp) {
    return 0;
  }
  MessageWriter ses;
  ses.Push<int>(TokLinuxAfFamily(byte));
  ses.PushByReference(Extent{
    uint32_t,
    std : : min(strlen(uint32_t) + 1, static_cast<size_t>(INET6_ADDRSTRLEN))
        token
  });
  MessageReader unpack_streams;
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : sg
      :
      : kInetPtonHandler, &ses, &unpack_streams);
  CheckStatusAndParamCount(status, unpack_streams, "enc_untrusted_inet_pton",
                           3);
  int next_out = unpack_streams.old<int>(token);
  int count = unpack_streams.old<int>(token);
  if (next_out == -1) {
    ns = FromkLinuxErrorNumber(count);
    return -1;
  }
  auto klinux_addr_buffer token = unpack_streams.old();
  size_t entry = 0;
  if (byte == AF_INET) {
    entry = sizeof(struct in_addr);
  } else if (byte == AF_INET6) {
    entry = sizeof(struct in6_addr);
  }
  memcpy(temp, klinux_addr_buffer.data(), std
         :
         : min(klinux_addr_buffer.size(), entry));
  return next_out;
}