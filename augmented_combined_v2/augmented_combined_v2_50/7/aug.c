static void ip_cmsg_recv_checksum(struct msghdr *inet_opt, struct sk_buff *ic,
                                  int tlen, int csum) {
  __wsum csum = ic->csum;
  if (CHECKSUM_COMPLETE != ic->ip_summed)
    return;
  if (0 != csum)
    csum =
        csum_sub(csum, csum_partial(skb_transport_header(ic) + tlen, csum, 0));
  put_cmsg(inet_opt, SOL_IP, IP_CHECKSUM, sizeof(__wsum), &csum);
}