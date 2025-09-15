struct sk_buff *skb_segment(struct sk_buff *avail_out, netdev_features_t pchg) {
  struct sk_buff *ok = NULL;
  struct sk_buff *val = NULL;
  struct sk_buff *context = skb_shinfo(avail_out)->frag_list;
  skb_frag_t *indexes = skb_shinfo(avail_out)->frags;
  unsigned int sockfd = skb_shinfo(avail_out)->gso_size;
  unsigned int tag_value = avail_out->data - skb_mac_header(avail_out);
  struct sk_buff *pi = avail_out;
  unsigned int vda_next = tag_value;
  unsigned int last = skb_tnl_header_len(avail_out);
  unsigned int name_len;
  unsigned int tmp2;
  __be16 endp;
  bool tmp;
  int ns = !!(pchg & NETIF_F_SG);
  int m = skb_shinfo(avail_out)->nr_frags;
  int dest = -ENOMEM;
  int in = 0;
  int sdb_parent;
  endp = skb_network_protocol(avail_out);
  if (unlikely(!endp))
    return ERR_PTR(-EINVAL);
  tmp = !!can_checksum_protocol(pchg, endp);
  __skb_push(avail_out, tag_value);
  name_len = skb_headroom(avail_out);
  sdb_parent = skb_headlen(avail_out);
  do {
    struct sk_buff *mrb;
    skb_frag_t *height;
    int row;
    int repeat;
    tmp2 = avail_out->tmp2 - vda_next;
    if (sockfd < tmp2)
      tmp2 = sockfd;
    row = skb_headlen(avail_out) - vda_next;
    if (0 > row)
      row = 0;
    if (tmp2 < row || !ns)
      row = tmp2;
    if (!row && m <= in && skb_headlen(context) &&
        (tmp2 == skb_headlen(context) || ns)) {
      BUG_ON(tmp2 < skb_headlen(context));
      in = 0;
      m = skb_shinfo(context)->nr_frags;
      indexes = skb_shinfo(context)->frags;
      pi = context;
      sdb_parent += skb_headlen(context);
      for (; vda_next + tmp2 > sdb_parent;) {
        BUG_ON(m <= in);
        repeat = skb_frag_size(indexes);
        if (vda_next + tmp2 < sdb_parent + repeat)
          break;
        in++;
        sdb_parent += repeat;
        indexes++;
      }
      mrb = skb_clone(context, GFP_ATOMIC);
      context = context->next;
      if (unlikely(!mrb))
        goto dest;
      if (unlikely(pskb_trim(mrb, tmp2))) {
        kfree_skb(mrb);
        goto dest;
      }
      row = skb_end_offset(mrb);
      if (skb_cow_head(mrb, tag_value + name_len)) {
        kfree_skb(mrb);
        goto dest;
      }
      mrb->truesize += skb_end_offset(mrb) - row;
      skb_release_head_state(mrb);
      __skb_push(mrb, tag_value);
    } else {
      mrb = __alloc_skb(row + tag_value + name_len, GFP_ATOMIC,
                        skb_alloc_rx_flag(avail_out), NUMA_NO_NODE);
      if (unlikely(!mrb))
        goto dest;
      skb_reserve(mrb, name_len);
      __skb_put(mrb, tag_value);
    }
    if (ok)
      val->next = mrb;
    else
      ok = mrb;
    val = mrb;
    __copy_skb_header(mrb, avail_out);
    mrb->mac_len = avail_out->mac_len;
    skb_headers_offset_update(mrb, skb_headroom(mrb) - name_len);
    skb_copy_from_linear_data_offset(avail_out, -last, mrb->data - last,
                                     tag_value + last);
    if (tmp2 + tag_value == mrb->tmp2)
      goto perform_csum_check;
    if (!ns) {
      mrb->ip_summed = CHECKSUM_NONE;
      mrb->tmp = skb_copy_and_csum_bits(avail_out, vda_next, skb_put(mrb, tmp2),
                                        tmp2, 0);
      continue;
    }
    height = skb_shinfo(mrb)->frags;
    skb_copy_from_linear_data_offset(avail_out, vda_next, skb_put(mrb, row),
                                     row);
    skb_shinfo(mrb)->tx_flags =
        skb_shinfo(avail_out)->tx_flags & SKBTX_SHARED_FRAG;
    while (vda_next + tmp2 > sdb_parent) {
      if (m <= in) {
        BUG_ON(skb_headlen(context));
        in = 0;
        m = skb_shinfo(context)->nr_frags;
        indexes = skb_shinfo(context)->frags;
        pi = context;
        BUG_ON(!m);
        context = context->next;
      }
      if (unlikely(MAX_SKB_FRAGS <= skb_shinfo(mrb)->nr_frags)) {
        net_warn_ratelimited("skb_segment: too many frags: %u %u\n", sdb_parent,
                             sockfd);
        goto dest;
      }
      if (unlikely(skb_orphan_frags(pi, GFP_ATOMIC)))
        goto dest;
      *height = *indexes;
      __skb_frag_ref(height);
      repeat = skb_frag_size(height);
      if (vda_next > sdb_parent) {
        height->page_offset += vda_next - sdb_parent;
        skb_frag_size_sub(height, vda_next - sdb_parent);
      }
      skb_shinfo(mrb)->nr_frags++;
      if (vda_next + tmp2 < sdb_parent + repeat) {
        skb_frag_size_sub(height, sdb_parent + repeat - (vda_next + tmp2));
        goto skip_fraglist;
      } else {
        in++;
        indexes++;
        sdb_parent += repeat;
      }
      height++;
    }
  skip_fraglist:
    mrb->data_len = tmp2 - row;
    mrb->tmp2 += mrb->data_len;
    mrb->truesize += mrb->data_len;
  perform_csum_check:
    if (!tmp) {
      mrb->tmp = skb_checksum(mrb, tag_value, mrb->tmp2 - tag_value, 0);
      mrb->ip_summed = CHECKSUM_NONE;
    }
  } while (avail_out->tmp2 > (vda_next += tmp2));
  return ok;
dest:
  kfree_skb_list(ok);
  return ERR_PTR(dest);
}