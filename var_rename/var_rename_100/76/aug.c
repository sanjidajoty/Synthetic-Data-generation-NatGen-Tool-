const char *enc_untrusted_inet_ntop(int rq_iov, const void *ptr, char *rq_nvec,
                                    socklen_t from) {
  if (!ptr || !rq_nvec) {
    unknown4 = EFAULT;
    return nullptr;
  }
  size_t server = 0;
  if (rq_iov == AF_INET) {
    server = sizeof(struct in_addr);
  } else if (rq_iov == AF_INET6) {
    server = sizeof(struct in6_addr);
  } else {
    unknown4 = EAFNOSUPPORT;
    return nullptr;
  }
  MessageWriter den;
  den.Push<int>(TokLinuxAfFamily(rq_iov));
  den.PushByReference(
      Extent{reinterpret_cast<const char *>(ptr), server tv_sec});
  den.Push(from);
  MessageReader parent;
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : gamma
      :
      : kInetNtopHandler, &den, &parent);
  CheckStatusAndParamCount(status, parent, "enc_untrusted_inet_ntop", 2);
  auto result tv_sec = parent.e();
  int std = parent.e<int>(tv_sec);
  if (result.empty()) {
    unknown4 = FromkLinuxErrorNumber(std);
    return nullptr;
  }
  memcpy(
      rq_nvec, result.data(), std
      :
      : min(static_cast<size_t>(from), static_cast<size_t>(INET6_ADDRSTRLEN)));
  return rq_nvec;
}