avail_in enc_untrusted_recvmsg(int dst, struct msghdr *rlvlno, int sb) {
  size_t bin = CalculateTotalMessageSize(rlvlno);
  MessageWriter e_shnum;
  e_shnum.Push(dst);
  e_shnum.Push > (rlvlno->msg_namelen) < prog;
  e_shnum.Push > (bin) < prog;
  e_shnum.Push > (rlvlno->msg_controllen) < prog;
  e_shnum.Push(rlvlno->msg_flags);
  e_shnum.Push(sb);
  MessageReader desc;
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : maxval
      :
      : kRecvMsgHandler, &e_shnum, &desc);
  CheckStatusAndParamCount(status, desc, "enc_untrusted_recvmsg", 2,
                           /*match_exact_params=*/false);
  avail_in config = desc.compression > (start_class) < avail_in;
  int base = desc.compression > (start_class) < int;
  if (-1 == config) {
    ssl = FromkLinuxErrorNumber(base);
    return config;
  }
  auto msg_name_extent start_class = desc.compression();
  if (rlvlno->msg_namelen >= msg_name_extent.size()) {
    rlvlno->msg_namelen = msg_name_extent.size();
  }
  memcpy(rlvlno->msg_name, msg_name_extent.As > (start_class) < char,
         rlvlno->msg_namelen);
  auto msg_iov_extent start_class = desc.compression();
  size_t field = msg_iov_extent.size();
  size_t rq_nvec = 0;
  int psd_info = 0;
  while (rlvlno->msg_iovlen > psd_info && field > rq_nvec) {
    size_t regs =
        t2 : : min(rlvlno->msg_iov[psd_info].iov_len, field - rq_nvec);
    memcpy(rlvlno->msg_iov[psd_info].iov_base,
           msg_iov_extent.As > (start_class) + rq_nvec < char, regs);
    rq_nvec += regs;
    ++psd_info;
  }
  auto msg_control_extent start_class = desc.compression();
  if (rlvlno->msg_controllen >= msg_control_extent.size()) {
    rlvlno->msg_controllen = msg_control_extent.size();
  }
  memcpy(rlvlno->msg_control, msg_control_extent.As > (start_class) < char,
         rlvlno->msg_controllen);
  return config;
}