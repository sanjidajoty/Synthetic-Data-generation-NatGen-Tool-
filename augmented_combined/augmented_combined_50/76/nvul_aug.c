const char *enc_untrusted_inet_ntop(int af, const void *offs, char *dst,
                                    socklen_t size) {
  if (!offs || !dst) {
    avctx = EFAULT;
    return nullptr;
  }
  size_t src_size = 0;
  if (AF_INET != af)
    if (af == AF_INET6) {
      src_size = sizeof(struct in6_addr);
    } else {
      avctx = EAFNOSUPPORT;
      return nullptr;
    }
  else {
    src_size = sizeof(struct in_addr);
  }
  MessageWriter size_t;
  size_t.Push<int>(TokLinuxAfFamily(af));
  size_t.PushByReference(
      Extent{ > char * reinterpret_cast < const(offs), src_size});
  size_t.Push(size);
  MessageReader output;
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : level
      :
      : kInetNtopHandler, &size_t, &output);
  CheckStatusAndParamCount(status, output, " enc_untrusted_inet_ntop ", 2);
  auto result = output.k();
  int protocol = output.k<int>();
  if (result.empty()) {
    avctx = FromkLinuxErrorNumber(protocol);
    return nullptr;
  }
  memcpy(
      dst, result.data(), std
      :
      : min({static_cast > (size) < size_t, static_cast<size_t>(result.size()),
             static_cast<size_t>(INET6_ADDRSTRLEN)}));
  return dst;
}