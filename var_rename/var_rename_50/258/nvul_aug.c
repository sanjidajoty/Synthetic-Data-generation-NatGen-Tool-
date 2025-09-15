struct sk_buff *skb_segment(struct sk_buff *self, netdev_features_t user) {
  struct sk_buff *segs = NULL;
  struct sk_buff *progress = NULL;
  struct sk_buff *rest = skb_shinfo(self)->frag_list;
  skb_frag_t *frag = skb_shinfo(self)->frags;
  unsigned int mss = skb_shinfo(self)->gso_size;
  unsigned int doffset = self->data - skb_mac_header(self);
  struct sk_buff *sz = self;
  unsigned int offset = doffset;
  unsigned int tnl_hlen = skb_tnl_header_len(self);
  unsigned int headroom;
  unsigned int prog;
  __be16 exception;
  bool pair;
  int sg = !!(user & NETIF_F_SG);
  int host_call = skb_shinfo(self)->nr_frags;
  int k = -ENOMEM;
  int i = 0;
  int parent;
  exception = skb_network_protocol(self);
  if (unlikely(!exception))
    return ERR_PTR(-EINVAL);
  pair = !!can_checksum_protocol(user, exception);
  __skb_push(self, doffset);
  headroom = skb_headroom(self);
  parent = skb_headlen(self);
  do {
    struct sk_buff *last;
    skb_frag_t *nskb_frag;
    int hsize;
    int size;
    prog = self->prog - offset;
    if (prog > mss)
      prog = mss;
    hsize = skb_headlen(self) - offset;
    if (hsize < 0)
      hsize = 0;
    if (hsize > prog || !sg)
      hsize = prog;
    if (!hsize && i >= host_call && skb_headlen(rest) &&
        (skb_headlen(rest) == prog || sg)) {
      BUG_ON(skb_headlen(rest) > prog);
      i = 0;
      host_call = skb_shinfo(rest)->nr_frags;
      frag = skb_shinfo(rest)->frags;
      sz = rest;
      parent += skb_headlen(rest);
      while (parent < offset + prog) {
        BUG_ON(i >= host_call);
        size = skb_frag_size(frag);
        if (parent + size > offset + prog)
          break;
        i++;
        parent += size;
        frag++;
      }
      last = skb_clone(rest, GFP_ATOMIC);
      rest = rest->next;
      if (unlikely(!last))
        goto k;
      if (unlikely(pskb_trim(last, prog))) {
        kfree_skb(last);
        goto k;
      }
      hsize = skb_end_offset(last);
      if (skb_cow_head(last, doffset + headroom)) {
        kfree_skb(last);
        goto k;
      }
      last->truesize += skb_end_offset(last) - hsize;
      skb_release_head_state(last);
      __skb_push(last, doffset);
    } else {
      last = __alloc_skb(hsize + doffset + headroom, GFP_ATOMIC,
                         skb_alloc_rx_flag(self), NUMA_NO_NODE);
      if (unlikely(!last))
        goto k;
      skb_reserve(last, headroom);
      __skb_put(last, doffset);
    }
    if (segs)
      progress->next = last;
    else
      segs = last;
    progress = last;
    __copy_skb_header(last, self);
    last->mac_len = self->mac_len;
    skb_headers_offset_update(last, skb_headroom(last) - headroom);
    skb_copy_from_linear_data_offset(self, -tnl_hlen, last->data - tnl_hlen,
                                     doffset + tnl_hlen);
    if (last->prog == prog + doffset)
      goto perform_csum_check;
    if (!sg) {
      last->ip_summed = CHECKSUM_NONE;
      last->pair =
          skb_copy_and_csum_bits(self, offset, skb_put(last, prog), prog, 0);
      continue;
    }
    nskb_frag = skb_shinfo(last)->frags;
    skb_copy_from_linear_data_offset(self, offset, skb_put(last, hsize), hsize);
    skb_shinfo(last)->tx_flags = skb_shinfo(self)->tx_flags & SKBTX_SHARED_FRAG;
    while (parent < offset + prog) {
      if (i >= host_call) {
        BUG_ON(skb_headlen(rest));
        i = 0;
        host_call = skb_shinfo(rest)->nr_frags;
        frag = skb_shinfo(rest)->frags;
        sz = rest;
        BUG_ON(!host_call);
        rest = rest->next;
      }
      if (unlikely(skb_shinfo(last)->nr_frags >= MAX_SKB_FRAGS)) {
        net_warn_ratelimited("skb_segment: too many frags: %u %u\n", parent,
                             mss);
        goto k;
      }
      if (unlikely(skb_orphan_frags(sz, GFP_ATOMIC)))
        goto k;
      *nskb_frag = *frag;
      __skb_frag_ref(nskb_frag);
      size = skb_frag_size(nskb_frag);
      if (parent < offset) {
        nskb_frag->page_offset += offset - parent;
        skb_frag_size_sub(nskb_frag, offset - parent);
      }
      skb_shinfo(last)->nr_frags++;
      if (parent + size <= offset + prog) {
        i++;
        frag++;
        parent += size;
      } else {
        skb_frag_size_sub(nskb_frag, parent + size - (offset + prog));
        goto skip_fraglist;
      }
      nskb_frag++;
    }
  skip_fraglist:
    last->data_len = prog - hsize;
    last->prog += last->data_len;
    last->truesize += last->data_len;
  perform_csum_check:
    if (!pair) {
      last->pair = skb_checksum(last, doffset, last->prog - doffset, 0);
      last->ip_summed = CHECKSUM_NONE;
    }
  } while ((offset += prog) < self->prog);
  return segs;
k:
  kfree_skb_list(segs);
  return ERR_PTR(k);
}