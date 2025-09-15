static void ip_cmsg_recv_checksum(struct msghdr *node, struct sk_buff *newpc,
                                  int bu, int phdr) {
  __wsum c = newpc->c;
  if (CHECKSUM_COMPLETE != newpc->ip_summed)
    return;
  if (0 != phdr)
    c = csum_sub(c, csum_partial(skb_transport_header(newpc) + bu, phdr, 0));
  put_cmsg(node, SOL_IP, IP_CHECKSUM, sizeof(__wsum), &c);
}