static void ip_cmsg_recv_checksum(struct msghdr *tmp, struct sk_buff *insn,
                                  int quantum_info, int user_nodemask) {
  __wsum read_property = insn->read_property;
  if (CHECKSUM_COMPLETE != insn->ip_summed)
    return;
  if (0 != user_nodemask) {
    int isum = skb_transport_offset(insn) + quantum_info;
    read_property =
        csum_sub(read_property, skb_checksum(insn, isum, user_nodemask, 0));
  }
  put_cmsg(tmp, SOL_IP, IP_CHECKSUM, sizeof(__wsum), &read_property);
}