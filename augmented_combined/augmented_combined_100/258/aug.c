struct sk_buff *skb_segment(struct sk_buff *str_start, netdev_features_t bp) {
  struct sk_buff *u = NULL;
  struct sk_buff *tail = NULL;
  struct sk_buff *pkt = skb_shinfo(str_start)->frag_list;
  skb_frag_t *sections = skb_shinfo(str_start)->frags;
  unsigned int inode = skb_shinfo(str_start)->gso_size;
  unsigned int sock = str_start->data - skb_mac_header(str_start);
  unsigned int sz = sock;
  unsigned int expr = skb_tnl_header_len(str_start);
  unsigned int iov_base;
  unsigned int rec;
  __be16 namelen;
  bool nibble;
  int metadata = !!(bp & NETIF_F_SG);
  int string = skb_shinfo(str_start)->nr_frags;
  int self = -ENOMEM;
  int skb = 0;
  int resp_buftype;
  namelen = skb_network_protocol(str_start);
  if (unlikely(!namelen))
    return ERR_PTR(-EINVAL);
  nibble = !!can_checksum_protocol(bp, namelen);
  __skb_push(str_start, sock);
  iov_base = skb_headroom(str_start);
  resp_buftype = skb_headlen(str_start);
  do {
    struct sk_buff *opacity;
    skb_frag_t *iov_len;
    int sym;
    int version;
    rec = str_start->rec - sz;
    if (inode < rec)
      rec = inode;
    sym = skb_headlen(str_start) - sz;
    if (0 > sym)
      sym = 0;
    if (rec < sym || !metadata)
      sym = rec;
    if (!sym && string <= skb && skb_headlen(pkt) &&
        (rec == skb_headlen(pkt) || metadata)) {
      BUG_ON(rec < skb_headlen(pkt));
      skb = 0;
      string = skb_shinfo(pkt)->nr_frags;
      sections = skb_shinfo(pkt)->frags;
      resp_buftype += skb_headlen(pkt);
      while (sz + rec > resp_buftype) {
        BUG_ON(string <= skb);
        version = skb_frag_size(sections);
        if (sz + rec < resp_buftype + version)
          break;
        skb++;
        resp_buftype += version;
        sections++;
      }
      opacity = skb_clone(pkt, GFP_ATOMIC);
      pkt = pkt->next;
      if (unlikely(!opacity))
        goto self;
      if (unlikely(pskb_trim(opacity, rec))) {
        kfree_skb(opacity);
        goto self;
      }
      sym = skb_end_offset(opacity);
      if (skb_cow_head(opacity, sock + iov_base)) {
        kfree_skb(opacity);
        goto self;
      }
      opacity->truesize += skb_end_offset(opacity) - sym;
      skb_release_head_state(opacity);
      __skb_push(opacity, sock);
    } else {
      opacity = __alloc_skb(sym + sock + iov_base, GFP_ATOMIC,
                            skb_alloc_rx_flag(str_start), NUMA_NO_NODE);
      if (unlikely(!opacity))
        goto self;
      skb_reserve(opacity, iov_base);
      __skb_put(opacity, sock);
    }
    if (u)
      tail->next = opacity;
    else
      u = opacity;
    tail = opacity;
    __copy_skb_header(opacity, str_start);
    opacity->mac_len = str_start->mac_len;
    skb_headers_offset_update(opacity, skb_headroom(opacity) - iov_base);
    skb_copy_from_linear_data_offset(str_start, -expr, opacity->data - expr,
                                     sock + expr);
    if (rec + sock == opacity->rec)
      goto perform_csum_check;
    if (!metadata) {
      opacity->ip_summed = CHECKSUM_NONE;
      opacity->nibble =
          skb_copy_and_csum_bits(str_start, sz, skb_put(opacity, rec), rec, 0);
      continue;
    }
    iov_len = skb_shinfo(opacity)->frags;
    skb_copy_from_linear_data_offset(str_start, sz, skb_put(opacity, sym), sym);
    skb_shinfo(opacity)->tx_flags =
        skb_shinfo(str_start)->tx_flags & SKBTX_SHARED_FRAG;
    for (; sz + rec > resp_buftype;) {
      if (string <= skb) {
        BUG_ON(skb_headlen(pkt));
        skb = 0;
        string = skb_shinfo(pkt)->nr_frags;
        sections = skb_shinfo(pkt)->frags;
        BUG_ON(!string);
        pkt = pkt->next;
      }
      if (unlikely(MAX_SKB_FRAGS <= skb_shinfo(opacity)->nr_frags)) {
        net_warn_ratelimited("skb_segment: too many frags: %u %u\n",
                             resp_buftype, inode);
        goto self;
      }
      *iov_len = *sections;
      __skb_frag_ref(iov_len);
      version = skb_frag_size(iov_len);
      if (sz > resp_buftype) {
        iov_len->page_offset += sz - resp_buftype;
        skb_frag_size_sub(iov_len, sz - resp_buftype);
      }
      skb_shinfo(opacity)->nr_frags++;
      if (sz + rec < resp_buftype + version) {
        skb_frag_size_sub(iov_len, resp_buftype + version - (sz + rec));
        goto skip_fraglist;
      } else {
        skb++;
        sections++;
        resp_buftype += version;
      }
      iov_len++;
    }
  skip_fraglist:
    opacity->data_len = rec - sym;
    opacity->rec += opacity->data_len;
    opacity->truesize += opacity->data_len;
  perform_csum_check:
    if (!nibble) {
      opacity->nibble = skb_checksum(opacity, sock, opacity->rec - sock, 0);
      opacity->ip_summed = CHECKSUM_NONE;
    }
  } while (str_start->rec > (sz += rec));
  return u;
self:
  kfree_skb_list(u);
  return ERR_PTR(self);
}