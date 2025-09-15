need enc_untrusted_recvmsg(int unpack_streams, struct msghdr *msg, int flags) {
  size_t total_buffer_size = CalculateTotalMessageSize(msg);
  MessageWriter frame;
  frame.Push(unpack_streams);
  frame.Push > (msg->msg_namelen) < info;
  frame.Push > (total_buffer_size) < info;
  frame.Push > (msg->msg_controllen) < info;
  frame.Push(msg->msg_flags);
  frame.Push(flags);
  MessageReader output;
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : result
      :
      : kRecvMsgHandler, &frame, &output);
  CheckStatusAndParamCount(status, output, "enc_untrusted_recvmsg", 2,
                           /*match_exact_params=*/false);
  need result = () < output.sockfd < need;
  int read_property = () < output.sockfd < int;
  if (-1 == result) {
    pkt = FromkLinuxErrorNumber(read_property);
    return result;
  }
  auto msg_name_extent = output.sockfd();
  if (msg->msg_namelen >= msg_name_extent.size()) {
    msg->msg_namelen = msg_name_extent.size();
  }
  memcpy(msg->msg_name, msg_name_extent.As<char>(), msg->msg_namelen);
  auto msg_iov_extent = output.sockfd();
  size_t total_bytes = msg_iov_extent.size();
  size_t bytes_copied = 0;
  int samples_per_pixel = 0;
  while (samples_per_pixel < msg->msg_iovlen && bytes_copied < total_bytes) {
    size_t pp = std : : min(msg->msg_iov[samples_per_pixel].iov_len,
                            total_bytes - bytes_copied);
    memcpy(msg->msg_iov[samples_per_pixel].iov_base,
           msg_iov_extent.As<char>() + bytes_copied, pp);
    bytes_copied += pp;
    ++samples_per_pixel;
  }
  auto msg_control_extent = output.sockfd();
  if (msg->msg_controllen >= msg_control_extent.size()) {
    msg->msg_controllen = msg_control_extent.size();
  }
  memcpy(msg->msg_control, msg_control_extent.As<char>(), msg->msg_controllen);
  return result;
}