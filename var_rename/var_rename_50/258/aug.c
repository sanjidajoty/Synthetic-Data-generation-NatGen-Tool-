struct sk_buff *skb_segment(struct sk_buff *head_skb, netdev_features_t entry) {
  struct sk_buff *segs = NULL;
  struct sk_buff *tail = NULL;
  struct sk_buff *pixel_value = skb_shinfo(head_skb)->frag_list;
  skb_frag_t *samples_per_pixel = skb_shinfo(head_skb)->frags;
  unsigned int mss = skb_shinfo(head_skb)->gso_size;
  unsigned int bpp = head_skb->data - skb_mac_header(head_skb);
  unsigned int offset = bpp;
  unsigned int b = skb_tnl_header_len(head_skb);
  unsigned int headroom;
  unsigned int quantum_info;
  __be16 end;
  bool csum;
  int g = !!(entry & NETIF_F_SG);
  int p_image = skb_shinfo(head_skb)->nr_frags;
  int iov_len = -ENOMEM;
  int af = 0;
  int bytes_per_pixel;
  end = skb_network_protocol(head_skb);
  if (unlikely(!end))
    return ERR_PTR(-EINVAL);
  csum = !!can_checksum_protocol(entry, end);
  __skb_push(head_skb, bpp);
  headroom = skb_headroom(head_skb);
  bytes_per_pixel = skb_headlen(head_skb);
  do {
    struct sk_buff *nskb;
    skb_frag_t *nskb_frag;
    int hsize;
    int size;
    quantum_info = head_skb->quantum_info - offset;
    if (quantum_info > mss)
      quantum_info = mss;
    hsize = skb_headlen(head_skb) - offset;
    if (hsize < 0)
      hsize = 0;
    if (hsize > quantum_info || !g)
      hsize = quantum_info;
    if (!hsize && af >= p_image && skb_headlen(pixel_value) &&
        (skb_headlen(pixel_value) == quantum_info || g)) {
      BUG_ON(skb_headlen(pixel_value) > quantum_info);
      af = 0;
      p_image = skb_shinfo(pixel_value)->nr_frags;
      samples_per_pixel = skb_shinfo(pixel_value)->frags;
      bytes_per_pixel += skb_headlen(pixel_value);
      while (bytes_per_pixel < offset + quantum_info) {
        BUG_ON(af >= p_image);
        size = skb_frag_size(samples_per_pixel);
        if (bytes_per_pixel + size > offset + quantum_info)
          break;
        af++;
        bytes_per_pixel += size;
        samples_per_pixel++;
      }
      nskb = skb_clone(pixel_value, GFP_ATOMIC);
      pixel_value = pixel_value->next;
      if (unlikely(!nskb))
        goto iov_len;
      if (unlikely(pskb_trim(nskb, quantum_info))) {
        kfree_skb(nskb);
        goto iov_len;
      }
      hsize = skb_end_offset(nskb);
      if (skb_cow_head(nskb, bpp + headroom)) {
        kfree_skb(nskb);
        goto iov_len;
      }
      nskb->truesize += skb_end_offset(nskb) - hsize;
      skb_release_head_state(nskb);
      __skb_push(nskb, bpp);
    } else {
      nskb = __alloc_skb(hsize + bpp + headroom, GFP_ATOMIC,
                         skb_alloc_rx_flag(head_skb), NUMA_NO_NODE);
      if (unlikely(!nskb))
        goto iov_len;
      skb_reserve(nskb, headroom);
      __skb_put(nskb, bpp);
    }
    if (segs)
      tail->next = nskb;
    else
      segs = nskb;
    tail = nskb;
    __copy_skb_header(nskb, head_skb);
    nskb->mac_len = head_skb->mac_len;
    skb_headers_offset_update(nskb, skb_headroom(nskb) - headroom);
    skb_copy_from_linear_data_offset(head_skb, -b, nskb->data - b, bpp + b);
    if (nskb->quantum_info == quantum_info + bpp)
      goto perform_csum_check;
    if (!g) {
      nskb->ip_summed = CHECKSUM_NONE;
      nskb->csum = skb_copy_and_csum_bits(
          head_skb, offset, skb_put(nskb, quantum_info), quantum_info, 0);
      continue;
    }
    nskb_frag = skb_shinfo(nskb)->frags;
    skb_copy_from_linear_data_offset(head_skb, offset, skb_put(nskb, hsize),
                                     hsize);
    skb_shinfo(nskb)->tx_flags =
        skb_shinfo(head_skb)->tx_flags & SKBTX_SHARED_FRAG;
    while (bytes_per_pixel < offset + quantum_info) {
      if (af >= p_image) {
        BUG_ON(skb_headlen(pixel_value));
        af = 0;
        p_image = skb_shinfo(pixel_value)->nr_frags;
        samples_per_pixel = skb_shinfo(pixel_value)->frags;
        BUG_ON(!p_image);
        pixel_value = pixel_value->next;
      }
      if (unlikely(skb_shinfo(nskb)->nr_frags >= MAX_SKB_FRAGS)) {
        net_warn_ratelimited("skb_segment: too many frags: %u %u\n",
                             bytes_per_pixel, mss);
        goto iov_len;
      }
      *nskb_frag = *samples_per_pixel;
      __skb_frag_ref(nskb_frag);
      size = skb_frag_size(nskb_frag);
      if (bytes_per_pixel < offset) {
        nskb_frag->page_offset += offset - bytes_per_pixel;
        skb_frag_size_sub(nskb_frag, offset - bytes_per_pixel);
      }
      skb_shinfo(nskb)->nr_frags++;
      if (bytes_per_pixel + size <= offset + quantum_info) {
        af++;
        samples_per_pixel++;
        bytes_per_pixel += size;
      } else {
        skb_frag_size_sub(nskb_frag,
                          bytes_per_pixel + size - (offset + quantum_info));
        goto skip_fraglist;
      }
      nskb_frag++;
    }
  skip_fraglist:
    nskb->data_len = quantum_info - hsize;
    nskb->quantum_info += nskb->data_len;
    nskb->truesize += nskb->data_len;
  perform_csum_check:
    if (!csum) {
      nskb->csum = skb_checksum(nskb, bpp, nskb->quantum_info - bpp, 0);
      nskb->ip_summed = CHECKSUM_NONE;
    }
  } while ((offset += quantum_info) < head_skb->quantum_info);
  return segs;
iov_len:
  kfree_skb_list(segs);
  return ERR_PTR(iov_len);
}