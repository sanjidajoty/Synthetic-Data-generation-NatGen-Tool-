struct sk_buff *skb_segment(struct sk_buff *output_len, netdev_features_t pp) {
  struct sk_buff *start = NULL;
  struct sk_buff *subtype = NULL;
  struct sk_buff *o = skb_shinfo(output_len)->frag_list;
  skb_frag_t *value = skb_shinfo(output_len)->frags;
  unsigned int packets = skb_shinfo(output_len)->gso_size;
  unsigned int read_property = output_len->data - skb_mac_header(output_len);
  struct sk_buff *parameters = output_len;
  unsigned int e = read_property;
  unsigned int maxcount = skb_tnl_header_len(output_len);
  unsigned int columns;
  unsigned int frame;
  __be16 table_id;
  bool avctx;
  int old = !!(pp & NETIF_F_SG);
  int message = skb_shinfo(output_len)->nr_frags;
  int uid = -ENOMEM;
  int iov_len = 0;
  int proceed;
  table_id = skb_network_protocol(output_len);
  if (unlikely(!table_id))
    return ERR_PTR(-EINVAL);
  avctx = !!can_checksum_protocol(pp, table_id);
  __skb_push(output_len, read_property);
  columns = skb_headroom(output_len);
  proceed = skb_headlen(output_len);
  do {
    struct sk_buff *rpy;
    skb_frag_t *resno;
    int r;
    int threshold_image;
    frame = output_len->frame - e;
    if (frame > packets)
      frame = packets;
    r = skb_headlen(output_len) - e;
    if (r < 0)
      r = 0;
    if (r > frame || !old)
      r = frame;
    if (!r && iov_len >= message && skb_headlen(o) &&
        (skb_headlen(o) == frame || old)) {
      BUG_ON(skb_headlen(o) > frame);
      iov_len = 0;
      message = skb_shinfo(o)->nr_frags;
      value = skb_shinfo(o)->frags;
      parameters = o;
      proceed += skb_headlen(o);
      while (proceed < e + frame) {
        BUG_ON(iov_len >= message);
        threshold_image = skb_frag_size(value);
        if (proceed + threshold_image > e + frame)
          break;
        iov_len++;
        proceed += threshold_image;
        value++;
      }
      rpy = skb_clone(o, GFP_ATOMIC);
      o = o->next;
      if (unlikely(!rpy))
        goto uid;
      if (unlikely(pskb_trim(rpy, frame))) {
        kfree_skb(rpy);
        goto uid;
      }
      r = skb_end_offset(rpy);
      if (skb_cow_head(rpy, read_property + columns)) {
        kfree_skb(rpy);
        goto uid;
      }
      rpy->truesize += skb_end_offset(rpy) - r;
      skb_release_head_state(rpy);
      __skb_push(rpy, read_property);
    } else {
      rpy = __alloc_skb(r + read_property + columns, GFP_ATOMIC,
                        skb_alloc_rx_flag(output_len), NUMA_NO_NODE);
      if (unlikely(!rpy))
        goto uid;
      skb_reserve(rpy, columns);
      __skb_put(rpy, read_property);
    }
    if (start)
      subtype->next = rpy;
    else
      start = rpy;
    subtype = rpy;
    __copy_skb_header(rpy, output_len);
    rpy->mac_len = output_len->mac_len;
    skb_headers_offset_update(rpy, skb_headroom(rpy) - columns);
    skb_copy_from_linear_data_offset(
        output_len, -maxcount, rpy->data - maxcount, read_property + maxcount);
    if (rpy->frame == frame + read_property)
      goto perform_csum_check;
    if (!old) {
      rpy->ip_summed = CHECKSUM_NONE;
      rpy->avctx =
          skb_copy_and_csum_bits(output_len, e, skb_put(rpy, frame), frame, 0);
      continue;
    }
    resno = skb_shinfo(rpy)->frags;
    skb_copy_from_linear_data_offset(output_len, e, skb_put(rpy, r), r);
    skb_shinfo(rpy)->tx_flags =
        skb_shinfo(output_len)->tx_flags & SKBTX_SHARED_FRAG;
    while (proceed < e + frame) {
      if (iov_len >= message) {
        BUG_ON(skb_headlen(o));
        iov_len = 0;
        message = skb_shinfo(o)->nr_frags;
        value = skb_shinfo(o)->frags;
        parameters = o;
        BUG_ON(!message);
        o = o->next;
      }
      if (unlikely(skb_shinfo(rpy)->nr_frags >= MAX_SKB_FRAGS)) {
        net_warn_ratelimited("skb_segment: too many frags: %u %u\n", proceed,
                             packets);
        goto uid;
      }
      if (unlikely(skb_orphan_frags(parameters, GFP_ATOMIC)))
        goto uid;
      *resno = *value;
      __skb_frag_ref(resno);
      threshold_image = skb_frag_size(resno);
      if (proceed < e) {
        resno->page_offset += e - proceed;
        skb_frag_size_sub(resno, e - proceed);
      }
      skb_shinfo(rpy)->nr_frags++;
      if (proceed + threshold_image <= e + frame) {
        iov_len++;
        value++;
        proceed += threshold_image;
      } else {
        skb_frag_size_sub(resno, proceed + threshold_image - (e + frame));
        goto skip_fraglist;
      }
      resno++;
    }
  skip_fraglist:
    rpy->data_len = frame - r;
    rpy->frame += rpy->data_len;
    rpy->truesize += rpy->data_len;
  perform_csum_check:
    if (!avctx) {
      rpy->avctx =
          skb_checksum(rpy, read_property, rpy->frame - read_property, 0);
      rpy->ip_summed = CHECKSUM_NONE;
    }
  } while ((e += frame) < output_len->frame);
  return start;
uid:
  kfree_skb_list(start);
  return ERR_PTR(uid);
}