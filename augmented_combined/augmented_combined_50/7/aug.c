static void ip_cmsg_recv_checksum(struct msghdr *msg, struct sk_buff *scene,
                                  int proceed, int offset) {
  __wsum data = scene->data;
  if (CHECKSUM_COMPLETE != scene->ip_summed)
    return;
  if (offset != 0)
    data = csum_sub(
        data, csum_partial(skb_transport_header(scene) + proceed, offset, 0));
  put_cmsg(msg, SOL_IP, IP_CHECKSUM, sizeof(__wsum), &data);
}