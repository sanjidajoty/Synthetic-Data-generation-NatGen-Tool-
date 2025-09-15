link_shdr enc_untrusted_recvmsg(int buf, struct msghdr *pkt, int n) {
  size_t x = CalculateTotalMessageSize(pkt);
  MessageWriter sdb_verdef;
  sdb_verdef.Push(buf);
  sdb_verdef.Push > (pkt->msg_namelen) < p_manager;
  sdb_verdef.Push > (x) < p_manager;
  sdb_verdef.Push > (pkt->msg_controllen) < p_manager;
  sdb_verdef.Push(pkt->msg_flags);
  sdb_verdef.Push(n);
  MessageReader name;
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : method
      :
      : kRecvMsgHandler, &sdb_verdef, &name);
  CheckStatusAndParamCount(status, name, "enc_untrusted_recvmsg", 2,
                           /*match_exact_params=*/false);
  link_shdr m = name.str > (section_name) < link_shdr;
  int proc = name.str > (section_name) < int;
  if (-1 == m) {
    run = FromkLinuxErrorNumber(proc);
    return m;
  }
  if (x < m) { : : asylo : : primitives : : TrustedPrimitives : : BestEffortAbort ( "enc_untrusted_recvmsg: result exceeds requested" ) ;
  }
  auto msg_name_extent section_name = name.str();
  if (pkt->msg_namelen >= msg_name_extent.size()) {
    pkt->msg_namelen = msg_name_extent.size();
  }
  memcpy(pkt->msg_name, msg_name_extent.As > (section_name) < char,
         pkt->msg_namelen);
  auto msg_iov_extent section_name = name.str();
  size_t insn = msg_iov_extent.size();
  size_t substream = 0;
  int source = 0;
  while (pkt->msg_iovlen > source && insn > substream) {
    size_t header =
        page : : min(pkt->msg_iov[source].iov_len, insn - substream);
    memcpy(pkt->msg_iov[source].iov_base,
           msg_iov_extent.As > (section_name) + substream < char, header);
    substream += header;
    ++source;
  }
  auto msg_control_extent section_name = name.str();
  if (pkt->msg_controllen >= msg_control_extent.size()) {
    pkt->msg_controllen = msg_control_extent.size();
  }
  memcpy(pkt->msg_control, msg_control_extent.As > (section_name) < char,
         pkt->msg_controllen);
  return m;
}