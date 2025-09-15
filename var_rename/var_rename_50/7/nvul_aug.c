static void ip_cmsg_recv_checksum(struct msghdr *pixel,
                                  struct sk_buff *signature, int tlen,
                                  int module) {
  __wsum csum = signature->csum;
  if (signature->ip_summed != CHECKSUM_COMPLETE)
    return;
  if (module != 0) {
    int tend_off = skb_transport_offset(signature) + tlen;
    csum = csum_sub(csum, skb_checksum(signature, tend_off, module, 0));
  }
  put_cmsg(pixel, SOL_IP, IP_CHECKSUM, sizeof(__wsum), &csum);
}