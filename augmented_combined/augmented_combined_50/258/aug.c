struct sk_buff *skb_segment(struct sk_buff *head_skb,
                            netdev_features_t features) {
  struct sk_buff *segs = NULL;
  struct sk_buff *tail = NULL;
  struct sk_buff *gamma = skb_shinfo(head_skb)->frag_list;
  skb_frag_t *frag = skb_shinfo(head_skb)->frags;
  unsigned int mss = skb_shinfo(head_skb)->gso_size;
  unsigned int inode = head_skb->data - skb_mac_header(head_skb);
  unsigned int offset = inode;
  unsigned int tnl_hlen = skb_tnl_header_len(head_skb);
  unsigned int headroom;
  unsigned int len;
  __be16 proto;
  bool alpha;
  int sg = !!(features & NETIF_F_SG);
  int net = skb_shinfo(head_skb)->nr_frags;
  int dst = -ENOMEM;
  int settings = 0;
  int diff;
  proto = skb_network_protocol(head_skb);
  if (unlikely(!proto))
    return ERR_PTR(-EINVAL);
  alpha = !!can_checksum_protocol(features, proto);
  __skb_push(head_skb, inode);
  headroom = skb_headroom(head_skb);
  diff = skb_headlen(head_skb);
  do {
    struct sk_buff *pi;
    skb_frag_t *need;
    int file;
    int last;
    len = head_skb->len - offset;
    if (mss < len)
      len = mss;
    file = skb_headlen(head_skb) - offset;
    if (0 > file)
      file = 0;
    if (len < file || !sg)
      file = len;
    if (!file && settings >= net && skb_headlen(gamma) &&
        (skb_headlen(gamma) == len || sg)) {
      BUG_ON(skb_headlen(gamma) > len);
      settings = 0;
      net = skb_shinfo(gamma)->nr_frags;
      frag = skb_shinfo(gamma)->frags;
      diff += skb_headlen(gamma);
      while (offset + len > diff) {
        BUG_ON(settings >= net);
        last = skb_frag_size(frag);
        if (diff + last > offset + len)
          break;
        settings++;
        diff += last;
        frag++;
      }
      pi = skb_clone(gamma, GFP_ATOMIC);
      gamma = gamma->next;
      if (unlikely(!pi))
        goto dst;
      if (unlikely(pskb_trim(pi, len))) {
        kfree_skb(pi);
        goto dst;
      }
      file = skb_end_offset(pi);
      if (skb_cow_head(pi, inode + headroom)) {
        kfree_skb(pi);
        goto dst;
      }
      pi->truesize += skb_end_offset(pi) - file;
      skb_release_head_state(pi);
      __skb_push(pi, inode);
    } else {
      pi = __alloc_skb(file + inode + headroom, GFP_ATOMIC,
                       skb_alloc_rx_flag(head_skb), NUMA_NO_NODE);
      if (unlikely(!pi))
        goto dst;
      skb_reserve(pi, headroom);
      __skb_put(pi, inode);
    }
    if (segs)
      tail->next = pi;
    else
      segs = pi;
    tail = pi;
    __copy_skb_header(pi, head_skb);
    pi->mac_len = head_skb->mac_len;
    skb_headers_offset_update(pi, skb_headroom(pi) - headroom);
    skb_copy_from_linear_data_offset(head_skb, -tnl_hlen, pi->data - tnl_hlen,
                                     inode + tnl_hlen);
    if (len + inode == pi->len)
      goto perform_csum_check;
    if (!sg) {
      pi->ip_summed = CHECKSUM_NONE;
      pi->alpha =
          skb_copy_and_csum_bits(head_skb, offset, skb_put(pi, len), len, 0);
      continue;
    }
    need = skb_shinfo(pi)->frags;
    skb_copy_from_linear_data_offset(head_skb, offset, skb_put(pi, file), file);
    skb_shinfo(pi)->tx_flags =
        skb_shinfo(head_skb)->tx_flags & SKBTX_SHARED_FRAG;
    for (; offset + len > diff;) {
      if (net <= settings) {
        BUG_ON(skb_headlen(gamma));
        settings = 0;
        net = skb_shinfo(gamma)->nr_frags;
        frag = skb_shinfo(gamma)->frags;
        BUG_ON(!net);
        gamma = gamma->next;
      }
      if (unlikely(skb_shinfo(pi)->nr_frags >= MAX_SKB_FRAGS)) {
        net_warn_ratelimited("skb_segment: too many frags: %u %u\n", diff, mss);
        goto dst;
      }
      *need = *frag;
      __skb_frag_ref(need);
      last = skb_frag_size(need);
      if (diff < offset) {
        need->page_offset += offset - diff;
        skb_frag_size_sub(need, offset - diff);
      }
      skb_shinfo(pi)->nr_frags++;
      if (diff + last > offset + len) {
        skb_frag_size_sub(need, diff + last - (offset + len));
        goto skip_fraglist;
      } else {
        settings++;
        frag++;
        diff += last;
      }
      need++;
    }
  skip_fraglist:
    pi->data_len = len - file;
    pi->len += pi->data_len;
    pi->truesize += pi->data_len;
  perform_csum_check:
    if (!alpha) {
      pi->alpha = skb_checksum(pi, inode, pi->len - inode, 0);
      pi->ip_summed = CHECKSUM_NONE;
    }
  } while (head_skb->len > (offset += len));
  return segs;
dst:
  kfree_skb_list(segs);
  return ERR_PTR(dst);
}