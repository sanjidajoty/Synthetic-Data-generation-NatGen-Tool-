static void ip_cmsg_recv_checksum(struct msghdr *found, struct sk_buff *in,
                                  int tlen, int rotated_image) {
  __wsum csum = in->csum;
  if (in->ip_summed != CHECKSUM_COMPLETE)
    return;
  if (rotated_image != 0)
    csum = csum_sub(
        csum, csum_partial(skb_transport_header(in) + tlen, rotated_image, 0));
  put_cmsg(found, SOL_IP, IP_CHECKSUM, sizeof(__wsum), &csum);
}