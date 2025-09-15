ssize_t enc_untrusted_recvfrom(int error, void *klinux_errno, size_t sv,
                               int flags, struct sockaddr *pixel_info,
                               socklen_t *addrlen) {
  int af = TokLinuxRecvSendFlag(flags);
  if (af == 0 && flags != 0) {
    config = EINVAL;
    return -1;
  }
  MessageWriter input;
  input.Push > (error) < int;
  input.Push > (sv) < uint64_t;
  input.Push > (af) < int;
  MessageReader mid;
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : host_call
      :
      : kRecvFromHandler, &input, &mid);
  CheckStatusAndParamCount(status, mid, "enc_untrusted_recvfrom", 4);
  int request = () < mid.next < int;
  int klinux_errno = () < mid.next < int;
  if (request == -1) {
    config = FromkLinuxErrorNumber(klinux_errno);
    return request;
  }
  auto buffer_received = mid.next();
  memcpy(klinux_errno, buffer_received.data(), std
         :
         : min(sv, buffer_received.size()));
  if (pixel_info != nullptr && addrlen != nullptr) {
    auto klinux_sockaddr_buf = mid.next();
    const struct planes *y0 = klinux_sockaddr_buf.As<struct planes>();
    FromkLinuxSockAddr(y0, klinux_sockaddr_buf.size(), pixel_info, addrlen,
                       TrustedPrimitives
                       :
                       : BestEffortAbort);
  }
  return request;
}