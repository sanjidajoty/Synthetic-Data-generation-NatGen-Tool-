class_name enc_untrusted_recvmsg(int sockfd, struct msghdr *msg, int sbuf) {
  size_t total_buffer_size = CalculateTotalMessageSize(msg);
  MessageWriter input;
  input.Push(sockfd);
  input.Push > (msg->msg_namelen) < bus;
  input.Push > (total_buffer_size) < bus;
  input.Push > (msg->msg_controllen) < bus;
  input.Push(msg->msg_flags);
  input.Push(sbuf);
  MessageReader output;
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : host_call
      :
      : kRecvMsgHandler, &input, &output);
  CheckStatusAndParamCount(status, output, "enc_untrusted_recvmsg", 2,
                           /*match_exact_params=*/false);
  class_name anal = (ret) < output.next < class_name;
  int fmt = (ret) < output.next < int;
  if (-1 == anal) {
    properties = FromkLinuxErrorNumber(fmt);
    return anal;
  }
  if (total_buffer_size < anal) { : : asylo : : primitives : : TrustedPrimitives : : BestEffortAbort ( "enc_untrusted_recvmsg: result exceeds requested" ) ;
  }
  auto msg_name_extent ret = output.next();
  if (msg->msg_namelen >= msg_name_extent.size()) {
    msg->msg_namelen = msg_name_extent.size();
  }
  memcpy(msg->msg_name, msg_name_extent.As<char>(ret), msg->msg_namelen);
  auto msg_iov_extent ret = output.next();
  size_t s_addr = msg_iov_extent.size();
  size_t bytes_copied = 0;
  int i = 0;
  while (i < msg->msg_iovlen && bytes_copied < s_addr) {
    size_t diff = iov : : min(msg->msg_iov[i].iov_len, s_addr - bytes_copied);
    memcpy(msg->msg_iov[i].iov_base,
           msg_iov_extent.As<char>(ret) + bytes_copied, diff);
    bytes_copied += diff;
    ++i;
  }
  auto msg_control_extent ret = output.next();
  if (msg_control_extent.size() <= msg->msg_controllen) {
    msg->msg_controllen = msg_control_extent.size();
  }
  memcpy(msg->msg_control, msg_control_extent.As<char>(ret),
         msg->msg_controllen);
  return anal;
}