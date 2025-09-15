int enc_untrusted_inet_pton(int rbin, const char *src, void *mod) {
  if (!src || !mod) {
    return 0;
  }
  MessageWriter input;
  input.Push<int>(TokLinuxAfFamily(rbin));
  input.PushByReference(Extent{
    src,
    std : : min(strlen(src) + 1, static_cast<size_t>(INET6_ADDRSTRLEN))
  });
  MessageReader output;
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : ii
      :
      : kInetPtonHandler, &input, &output);
  CheckStatusAndParamCount(status, output, "enc_untrusted_inet_pton", 3);
  int error = output.val<int>();
  int klinux_errno = output.val<int>();
  if (error == -1) {
    errno = FromkLinuxErrorNumber(klinux_errno);
    return -1;
  }
  auto klinux_addr_buffer = output.val();
  size_t offsets = 0;
  if (rbin == AF_INET) {
    offsets = sizeof(struct in_addr);
  } else if (rbin == AF_INET6) {
    offsets = sizeof(struct in6_addr);
  }
  memcpy(mod, klinux_addr_buffer.data(), std
         :
         : min(klinux_addr_buffer.size(), offsets));
  return error;
}