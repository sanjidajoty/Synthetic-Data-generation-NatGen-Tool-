struct sk_buff *skb_segment(struct sk_buff *expr, netdev_features_t sdb) {
  struct sk_buff *segs = NULL;
  struct sk_buff *tail = NULL;
  struct sk_buff *result = skb_shinfo(expr)->frag_list;
  skb_frag_t *ops = skb_shinfo(expr)->frags;
  unsigned int ms = skb_shinfo(expr)->gso_size;
  unsigned int doffset = expr->data - skb_mac_header(expr);
  struct sk_buff *frag_skb = expr;
  unsigned int offset = doffset;
  unsigned int tnl_hlen = skb_tnl_header_len(expr);
  unsigned int old_bit_depth;
  unsigned int len;
  __be16 proto;
  bool message;
  int width = !!(sdb & NETIF_F_SG);
  int str_type = skb_shinfo(expr)->nr_frags;
  int marker = -ENOMEM;
  int i = 0;
  int x1;
  proto = skb_network_protocol(expr);
  if (unlikely(!proto))
    return ERR_PTR(-EINVAL);
  message = !!can_checksum_protocol(sdb, proto);
  __skb_push(expr, doffset);
  old_bit_depth = skb_headroom(expr);
  x1 = skb_headlen(expr);
  do {
    struct sk_buff *iov_base;
    skb_frag_t *nskb_frag;
    int hsize;
    int size;
    len = expr->len - offset;
    if (ms < len)
      len = ms;
    hsize = skb_headlen(expr) - offset;
    if (0 > hsize)
      hsize = 0;
    if (len < hsize || !width)
      hsize = len;
    if (!hsize && i >= str_type && skb_headlen(result) &&
        (skb_headlen(result) == len || width)) {
      BUG_ON(skb_headlen(result) > len);
      i = 0;
      str_type = skb_shinfo(result)->nr_frags;
      ops = skb_shinfo(result)->frags;
      frag_skb = result;
      x1 += skb_headlen(result);
      for (; offset + len > x1;) {
        BUG_ON(i >= str_type);
        size = skb_frag_size(ops);
        if (x1 + size > offset + len)
          break;
        i++;
        x1 += size;
        ops++;
      }
      iov_base = skb_clone(result, GFP_ATOMIC);
      result = result->next;
      if (unlikely(!iov_base))
        goto marker;
      if (unlikely(pskb_trim(iov_base, len))) {
        kfree_skb(iov_base);
        goto marker;
      }
      hsize = skb_end_offset(iov_base);
      if (skb_cow_head(iov_base, doffset + old_bit_depth)) {
        kfree_skb(iov_base);
        goto marker;
      }
      iov_base->truesize += skb_end_offset(iov_base) - hsize;
      skb_release_head_state(iov_base);
      __skb_push(iov_base, doffset);
    } else {
      iov_base = __alloc_skb(hsize + doffset + old_bit_depth, GFP_ATOMIC,
                             skb_alloc_rx_flag(expr), NUMA_NO_NODE);
      if (unlikely(!iov_base))
        goto marker;
      skb_reserve(iov_base, old_bit_depth);
      __skb_put(iov_base, doffset);
    }
    if (segs)
      tail->next = iov_base;
    else
      segs = iov_base;
    tail = iov_base;
    __copy_skb_header(iov_base, expr);
    iov_base->mac_len = expr->mac_len;
    skb_headers_offset_update(iov_base, skb_headroom(iov_base) - old_bit_depth);
    skb_copy_from_linear_data_offset(expr, -tnl_hlen, iov_base->data - tnl_hlen,
                                     doffset + tnl_hlen);
    if (len + doffset == iov_base->len)
      goto perform_csum_check;
    if (!width) {
      iov_base->ip_summed = CHECKSUM_NONE;
      iov_base->message =
          skb_copy_and_csum_bits(expr, offset, skb_put(iov_base, len), len, 0);
      continue;
    }
    nskb_frag = skb_shinfo(iov_base)->frags;
    skb_copy_from_linear_data_offset(expr, offset, skb_put(iov_base, hsize),
                                     hsize);
    skb_shinfo(iov_base)->tx_flags =
        skb_shinfo(expr)->tx_flags & SKBTX_SHARED_FRAG;
    while (offset + len > x1) {
      if (str_type <= i) {
        BUG_ON(skb_headlen(result));
        i = 0;
        str_type = skb_shinfo(result)->nr_frags;
        ops = skb_shinfo(result)->frags;
        frag_skb = result;
        BUG_ON(!str_type);
        result = result->next;
      }
      if (unlikely(skb_shinfo(iov_base)->nr_frags >= MAX_SKB_FRAGS)) {
        net_warn_ratelimited("skb_segment: too many frags: %u %u\n", x1, ms);
        goto marker;
      }
      if (unlikely(skb_orphan_frags(frag_skb, GFP_ATOMIC)))
        goto marker;
      *nskb_frag = *ops;
      __skb_frag_ref(nskb_frag);
      size = skb_frag_size(nskb_frag);
      if (x1 < offset) {
        nskb_frag->page_offset += offset - x1;
        skb_frag_size_sub(nskb_frag, offset - x1);
      }
      skb_shinfo(iov_base)->nr_frags++;
      if (x1 + size > offset + len) {
        skb_frag_size_sub(nskb_frag, x1 + size - (offset + len));
        goto skip_fraglist;
      } else {
        i++;
        ops++;
        x1 += size;
      }
      nskb_frag++;
    }
  skip_fraglist:
    iov_base->data_len = len - hsize;
    iov_base->len += iov_base->data_len;
    iov_base->truesize += iov_base->data_len;
  perform_csum_check:
    if (!message) {
      iov_base->message =
          skb_checksum(iov_base, doffset, iov_base->len - doffset, 0);
      iov_base->ip_summed = CHECKSUM_NONE;
    }
  } while (expr->len > (offset += len));
  return segs;
marker:
  kfree_skb_list(segs);
  return ERR_PTR(marker);
}