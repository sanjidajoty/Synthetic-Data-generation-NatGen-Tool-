static void ip_cmsg_recv_checksum(struct msghdr *c, struct sk_buff *msg,
                                  int clone, int dev) {
  __wsum size = msg->size;
  if (CHECKSUM_COMPLETE != msg->ip_summed)
    return;
  if (0 != dev) {
    int flags = skb_transport_offset(msg) + clone;
    size = csum_sub(size, skb_checksum(msg, flags, dev, 0));
  }
  put_cmsg(c, SOL_IP, IP_CHECKSUM, sizeof(__wsum), &size);
}