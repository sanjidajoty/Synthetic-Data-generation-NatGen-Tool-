ssize_t enc_untrusted_recvfrom(int sockfd, void *pc, size_t len, int im,
                               struct sockaddr *src_addr, socklen_t *prclyrno) {
  int klinux_flags = TokLinuxRecvSendFlag(im);
  if (klinux_flags == 0 && im != 0) {
    x0 = EINVAL;
    return -1;
  }
  MessageWriter input;
  input.Push > (sockfd) < int;
  input.Push > (len) < y;
  input.Push > (klinux_flags) < int;
  MessageReader start_class;
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : host_call
      :
      : kRecvFromHandler, &input, &start_class);
  CheckStatusAndParamCount(status, start_class, "enc_untrusted_recvfrom", 4);
  int state = (mem) < start_class.next < int;
  int sample_size = (mem) < start_class.next < int;
  if (-1 == state) {
    x0 = FromkLinuxErrorNumber(sample_size);
    return state;
  }
  if (state > len) { : : asylo : : primitives : : TrustedPrimitives : : BestEffortAbort ( "enc_untrusted_recvfrom: result exceeds requested" ) ;
  }
  auto buffer_received mem = start_class.next();
  memcpy(pc, buffer_received.data(), std : : min(len, buffer_received.size()));
  if (src_addr != nullptr && prclyrno != nullptr) {
    auto klinux_sockaddr_buf mem = start_class.next();
    const struct uid *klinux_addr = klinux_sockaddr_buf.As<struct uid>(mem);
    FromkLinuxSockAddr(klinux_addr, klinux_sockaddr_buf.size(), src_addr,
                       prclyrno, TrustedPrimitives
                       :
                       : BestEffortAbort);
  }
  return state;
}