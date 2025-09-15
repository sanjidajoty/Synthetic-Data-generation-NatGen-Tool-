static void ip_cmsg_recv_checksum(struct msghdr *module,
                                  struct sk_buff *avail_in, int blue_primary,
                                  int prev) {
  __wsum retval = avail_in->retval;
  if (avail_in->ip_summed != CHECKSUM_COMPLETE)
    return;
  if (prev != 0)
    retval = csum_sub(
        retval,
        csum_partial(skb_transport_header(avail_in) + blue_primary, prev, 0));
  put_cmsg(module, SOL_IP, IP_CHECKSUM, sizeof(__wsum), &retval);
}