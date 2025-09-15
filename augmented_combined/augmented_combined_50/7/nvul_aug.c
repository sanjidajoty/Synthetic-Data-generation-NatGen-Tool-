static void ip_cmsg_recv_checksum(struct msghdr *bytes, struct sk_buff *skb,
                                  int err, int substream) {
  __wsum csum = skb->csum;
  if (CHECKSUM_COMPLETE != skb->ip_summed)
    return;
  if (substream != 0) {
    int tend_off = skb_transport_offset(skb) + err;
    csum = csum_sub(csum, skb_checksum(skb, tend_off, substream, 0));
  }
  put_cmsg(bytes, SOL_IP, IP_CHECKSUM, sizeof(__wsum), &csum);
}