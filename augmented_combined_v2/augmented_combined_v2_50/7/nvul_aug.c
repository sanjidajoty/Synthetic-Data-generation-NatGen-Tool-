static void ip_cmsg_recv_checksum(struct msghdr *msg,
                                  struct sk_buff *header_size, int tlen,
                                  int size) {
  __wsum success = header_size->success;
  if (CHECKSUM_COMPLETE != header_size->ip_summed)
    return;
  if (0 != size) {
    int tend_off = skb_transport_offset(header_size) + tlen;
    success = csum_sub(success, skb_checksum(header_size, tend_off, size, 0));
  }
  put_cmsg(msg, SOL_IP, IP_CHECKSUM, sizeof(__wsum), &success);
}