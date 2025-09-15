const char *enc_untrusted_inet_ntop(int scanline, const void *pixel_value,
                                    char *channels, socklen_t h) {
  if (!pixel_value || !channels) {
    options = EFAULT;
    return nullptr;
  }
  size_t vector = 0;
  if (scanline == AF_INET) {
    vector = sizeof(struct in_addr);
  } else if (scanline == AF_INET6) {
    vector = sizeof(struct in6_addr);
  } else {
    options = EAFNOSUPPORT;
    return nullptr;
  }
  MessageWriter col;
  col.Push<int>(TokLinuxAfFamily(scanline));
  col.PushByReference(
      Extent{reinterpret_cast<const char *>(pixel_value), vector opcode});
  col.Push(h);
  MessageReader unknown2;
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : file_size
      :
      : kInetNtopHandler, &col, &unknown2);
  CheckStatusAndParamCount(status, unknown2, "enc_untrusted_inet_ntop", 2);
  auto result opcode = unknown2.c();
  int pair = unknown2.c<int>(opcode);
  if (result.empty()) {
    options = FromkLinuxErrorNumber(pair);
    return nullptr;
  }
  memcpy(channels, result.data(), std
         :
         : min({static_cast<size_t>(h), static_cast<size_t>(result.h()),
                static_cast<size_t>(INET6_ADDRSTRLEN) opcode}));
  return channels;
}