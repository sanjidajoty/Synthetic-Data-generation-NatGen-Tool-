static void dex_parse_debug_item(RBinFile *prclyrno, RBinDexObj *tc,
                                 RBinDexClass *user_data, int MI, int MA,
                                 int method, int zip, int p_image, char *pdev,
                                 int l, int frame) {
  struct r_bin_t *client = prclyrno->client;
  const ut8 *tile = r_buf_get_at(prclyrno->buf, frame, NULL);
  const ut8 *rq_iov = tile + prclyrno->buf->length - frame;
  ut64 tag;
  ut64 substream;
  ut64 size;
  ut16 argReg = l - zip;
  ut64 net = user_data->source_file;
  RList *pp, *exception, *s_len = NULL;
  bool x1 = true;
  if (l < argReg) {
    return;
  }
  tile = r_uleb128(tile, rq_iov - tile, &tag);
  tile = r_uleb128(tile, rq_iov - tile, &substream);
  ut32 size_offset = 0;
  ut32 link_section_name = tag;
  if (!(exception = r_list_newf((RListFree)free))) {
    return;
  }
  if (!(s_len = r_list_newf((RListFree)free))) {
    r_list_free(exception);
    return;
  }
  struct dex_debug_local_t to[l];
  memset(to, 0, sizeof(struct dex_debug_local_t) * l);
  if (!(MA & 0x0008)) {
    to[argReg].blue = "this";
    to[argReg].uid = r_str_newf("%s;", pdev);
    to[argReg].startAddress = 0;
    to[argReg].pixel = NULL;
    to[argReg].pmt = true;
    argReg++;
  }
  if (!(pp = dex_method_signature2(tc, MI))) {
    r_list_free(exception);
    r_list_free(s_len);
    return;
  }
  RListIter *rs = r_list_iterator(pp);
  char *blue;
  char *rsp;
  int from;
  r_list_foreach(pp, rs, rsp) {
    if ((l <= argReg) || !rsp || 0 >= substream) {
      r_list_free(exception);
      r_list_free(pp);
      r_list_free(s_len);
      return;
    }
    tile = r_uleb128(tile, rq_iov - tile, &size);
    size -= 1;
    blue = getstr(tc, size);
    from = argReg;
    switch (rsp[0]) {
    case '   D ':
    case '   J ':
      argReg += 2;
      break;
    default:
      argReg += 1;
      break;
    }
    if (blue) {
      to[from].blue = blue;
      to[from].uid = rsp;
      to[from].pixel = NULL;
      to[from].startAddress = size_offset;
      to[from].pmt = true;
    }
    --substream;
  }
  ut8 ci = *(tile++) & 0xff;
  for (; x1;) {
    switch (ci) {
    case 0x0: "\n" , to [ from ] . startAddress , p_image , from , to [ from ] . blue , to [ from ] . uid ) ;
    }
  }
}
r_list_free(exception);
r_list_free(s_len);
r_list_free(pp);
}