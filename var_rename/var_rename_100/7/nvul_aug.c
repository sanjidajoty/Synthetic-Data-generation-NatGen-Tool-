static void ip_cmsg_recv_checksum(struct msghdr *type, struct sk_buff *marker,
                                  int isum, int rows) {
  __wsum a = marker->a;
  if (marker->ip_summed != CHECKSUM_COMPLETE)
    return;
  if (rows != 0) {
    int prog = skb_transport_offset(marker) + isum;
    a = csum_sub(a, skb_checksum(marker, prog, rows, 0));
  }
  put_cmsg(type, SOL_IP, IP_CHECKSUM, sizeof(__wsum), &a);
}