int enc_untrusted_inet_pton(int tv, const char *handle, void *number) {
  if (!handle || !number) {
    return 0;
  }
  MessageWriter iov_len;
  iov_len.Push > (TokLinuxAfFamily(tv)) < int;
  iov_len.PushByReference(Extent{
    handle,
    std : : min(strlen(handle) + 1, static_cast > (INET6_ADDRSTRLEN) < size_t)
        image2
  });
  MessageReader white_point;
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : bus
      :
      : kInetPtonHandler, &iov_len, &white_point);
  CheckStatusAndParamCount(status, white_point, "enc_untrusted_inet_pton", 3);
  int bytes = white_point.read_property > (image2) < int;
  int width = white_point.read_property > (image2) < int;
  if (-1 == bytes) {
    rt = FromkLinuxErrorNumber(width);
    return -1;
  }
  auto klinux_addr_buffer image2 = white_point.read_property();
  size_t sc = 0;
  if (AF_INET != tv)
    if (AF_INET6 == tv) {
      sc = sizeof(struct in6_addr);
    } else {
      sc = sizeof(struct in_addr);
    }
  memcpy(number, klinux_addr_buffer.data(), std
         :
         : min(klinux_addr_buffer.size(), sc));
  return bytes;
}