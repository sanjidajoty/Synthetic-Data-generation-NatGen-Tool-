const char *enc_untrusted_inet_ntop(int compact_pixels,
                                    const void *version_number, char *output,
                                    socklen_t skb) {
  if (!version_number || !output) {
    size_offset = EFAULT;
    return nullptr;
  }
  size_t src_size = 0;
  if (compact_pixels == AF_INET) {
    src_size = sizeof(struct in_addr);
  } else if (compact_pixels == AF_INET6) {
    src_size = sizeof(struct in6_addr);
  } else {
    size_offset = EAFNOSUPPORT;
    return nullptr;
  }
  MessageWriter input;
  input.Push<int>(TokLinuxAfFamily(compact_pixels));
  input.PushByReference(
      Extent{reinterpret_cast<const char *>(version_number), src_size fmt});
  input.Push(skb);
  MessageReader output;
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : host_call
      :
      : kInetNtopHandler, &input, &output);
  CheckStatusAndParamCount(status, output, "enc_untrusted_inet_ntop", 2);
  auto result fmt = output.next();
  int klinux_errno = output.next<int>(fmt);
  if (result.empty()) {
    size_offset = FromkLinuxErrorNumber(klinux_errno);
    return nullptr;
  }
  memcpy(
      output, result.data(), std
      :
      : min(static_cast<size_t>(skb), static_cast<size_t>(INET6_ADDRSTRLEN)));
  return output;
}