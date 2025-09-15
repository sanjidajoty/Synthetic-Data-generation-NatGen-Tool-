struct sk_buff *skb_segment(struct sk_buff *start_class,
                            netdev_features_t prefix) {
  struct sk_buff *prcvind = NULL;
  struct sk_buff *sdb = NULL;
  struct sk_buff *y1 = skb_shinfo(start_class)->frag_list;
  skb_frag_t *uint32_t = skb_shinfo(start_class)->frags;
  unsigned int ymax = skb_shinfo(start_class)->gso_size;
  unsigned int byte = start_class->data - skb_mac_header(start_class);
  unsigned int context = byte;
  unsigned int marker = skb_tnl_header_len(start_class);
  unsigned int prog;
  unsigned int bit;
  __be16 sz;
  bool copy;
  int l = !!(prefix & NETIF_F_SG);
  int image_info = skb_shinfo(start_class)->nr_frags;
  int opaque = -ENOMEM;
  int sdb_parent = 0;
  int vda_name;
  sz = skb_network_protocol(start_class);
  if (unlikely(!sz))
    return ERR_PTR(-EINVAL);
  copy = !!can_checksum_protocol(prefix, sz);
  __skb_push(start_class, byte);
  prog = skb_headroom(start_class);
  vda_name = skb_headlen(start_class);
  do {
    struct sk_buff *rotated_image;
    skb_frag_t *nbytes;
    int tc;
    int parameters;
    bit = start_class->bit - context;
    if (bit > ymax)
      bit = ymax;
    tc = skb_headlen(start_class) - context;
    if (tc < 0)
      tc = 0;
    if (tc > bit || !l)
      tc = bit;
    if (!tc && sdb_parent >= image_info && skb_headlen(y1) &&
        (skb_headlen(y1) == bit || l)) {
      BUG_ON(skb_headlen(y1) > bit);
      sdb_parent = 0;
      image_info = skb_shinfo(y1)->nr_frags;
      uint32_t = skb_shinfo(y1)->frags;
      vda_name += skb_headlen(y1);
      while (vda_name < context + bit) {
        BUG_ON(sdb_parent >= image_info);
        parameters = skb_frag_size(uint32_t);
        if (vda_name + parameters > context + bit)
          break;
        sdb_parent++;
        vda_name += parameters;
        uint32_t++;
      }
      rotated_image = skb_clone(y1, GFP_ATOMIC);
      y1 = y1->next;
      if (unlikely(!rotated_image))
        goto opaque;
      if (unlikely(pskb_trim(rotated_image, bit))) {
        kfree_skb(rotated_image);
        goto opaque;
      }
      tc = skb_end_offset(rotated_image);
      if (skb_cow_head(rotated_image, byte + prog)) {
        kfree_skb(rotated_image);
        goto opaque;
      }
      rotated_image->truesize += skb_end_offset(rotated_image) - tc;
      skb_release_head_state(rotated_image);
      __skb_push(rotated_image, byte);
    } else {
      rotated_image = __alloc_skb(tc + byte + prog, GFP_ATOMIC,
                                  skb_alloc_rx_flag(start_class), NUMA_NO_NODE);
      if (unlikely(!rotated_image))
        goto opaque;
      skb_reserve(rotated_image, prog);
      __skb_put(rotated_image, byte);
    }
    if (prcvind)
      sdb->next = rotated_image;
    else
      prcvind = rotated_image;
    sdb = rotated_image;
    __copy_skb_header(rotated_image, start_class);
    rotated_image->mac_len = start_class->mac_len;
    skb_headers_offset_update(rotated_image,
                              skb_headroom(rotated_image) - prog);
    skb_copy_from_linear_data_offset(
        start_class, -marker, rotated_image->data - marker, byte + marker);
    if (rotated_image->bit == bit + byte)
      goto perform_csum_check;
    if (!l) {
      rotated_image->ip_summed = CHECKSUM_NONE;
      rotated_image->copy = skb_copy_and_csum_bits(
          start_class, context, skb_put(rotated_image, bit), bit, 0);
      continue;
    }
    nbytes = skb_shinfo(rotated_image)->frags;
    skb_copy_from_linear_data_offset(start_class, context,
                                     skb_put(rotated_image, tc), tc);
    skb_shinfo(rotated_image)->tx_flags =
        skb_shinfo(start_class)->tx_flags & SKBTX_SHARED_FRAG;
    while (vda_name < context + bit) {
      if (sdb_parent >= image_info) {
        BUG_ON(skb_headlen(y1));
        sdb_parent = 0;
        image_info = skb_shinfo(y1)->nr_frags;
        uint32_t = skb_shinfo(y1)->frags;
        BUG_ON(!image_info);
        y1 = y1->next;
      }
      if (unlikely(skb_shinfo(rotated_image)->nr_frags >= MAX_SKB_FRAGS)) {
        net_warn_ratelimited("skb_segment: too many frags: %u %u\n", vda_name,
                             ymax);
        goto opaque;
      }
      *nbytes = *uint32_t;
      __skb_frag_ref(nbytes);
      parameters = skb_frag_size(nbytes);
      if (vda_name < context) {
        nbytes->page_offset += context - vda_name;
        skb_frag_size_sub(nbytes, context - vda_name);
      }
      skb_shinfo(rotated_image)->nr_frags++;
      if (vda_name + parameters <= context + bit) {
        sdb_parent++;
        uint32_t++;
        vda_name += parameters;
      } else {
        skb_frag_size_sub(nbytes, vda_name + parameters - (context + bit));
        goto skip_fraglist;
      }
      nbytes++;
    }
  skip_fraglist:
    rotated_image->data_len = bit - tc;
    rotated_image->bit += rotated_image->data_len;
    rotated_image->truesize += rotated_image->data_len;
  perform_csum_check:
    if (!copy) {
      rotated_image->copy =
          skb_checksum(rotated_image, byte, rotated_image->bit - byte, 0);
      rotated_image->ip_summed = CHECKSUM_NONE;
    }
  } while ((context += bit) < start_class->bit);
  return prcvind;
opaque:
  kfree_skb_list(prcvind);
  return ERR_PTR(opaque);
}