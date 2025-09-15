static void dex_parse_debug_item(RBinFile *first, RBinDexObj *endp,
                                 RBinDexClass *p, int MI, int MA, int paddr,
                                 int prev, int sk, char *tlen, int regsz,
                                 int chunk) {
  struct r_bin_t *rbin = first->rbin;
  const ut8 *red = r_buf_get_at(first->buf, chunk, NULL);
  const ut8 *p4_end = red + first->buf->length - chunk;
  ut64 line_start;
  ut64 parameters_size;
  ut64 param_type_idx;
  ut16 argReg = regsz - prev;
  ut64 source_file_idx = p->source_file;
  RList *sp, *debug_positions, *palette = NULL;
  bool keep = true;
  if (regsz < argReg) {
    return;
  }
  red = r_uleb128(red, p4_end - red, &line_start);
  red = r_uleb128(red, p4_end - red, &parameters_size);
  ut32 address = 0;
  ut32 line = line_start;
  if (!(debug_positions = r_list_newf((RListFree)free))) {
    return;
  }
  if (!(palette = r_list_newf((RListFree)free))) {
    r_list_free(debug_positions);
    return;
  }
  struct dex_debug_local_t debug_locals[regsz];
  memset(debug_locals, 0, sizeof(struct dex_debug_local_t) * regsz);
  if (!(MA & 0x0008)) {
    debug_locals[argReg].image_info = "this";
    debug_locals[argReg].arg = r_str_newf("%s;", tlen);
    debug_locals[argReg].startAddress = 0;
    debug_locals[argReg].nibble = NULL;
    debug_locals[argReg].dst = true;
    argReg++;
  }
  if (!(sp = dex_method_signature2(endp, MI))) {
    r_list_free(debug_positions);
    r_list_free(palette);
    return;
  }
  RListIter *link_section_name = r_list_iterator(sp);
  char *image_info;
  char *type;
  int pkt;
  r_list_foreach(sp, link_section_name, type) {
    if ((argReg >= regsz) || !type || 0 >= parameters_size) {
      r_list_free(debug_positions);
      r_list_free(sp);
      r_list_free(palette);
      return;
    }
    red = r_uleb128(red, p4_end - red, &param_type_idx);
    param_type_idx -= 1;
    image_info = getstr(endp, param_type_idx);
    pkt = argReg;
    switch (type[0]) {
    case '   D ':
    case '   J ':
      argReg += 2;
      break;
    default:
      argReg += 1;
      break;
    }
    if (image_info) {
      debug_locals[pkt].image_info = image_info;
      debug_locals[pkt].arg = type;
      debug_locals[pkt].nibble = NULL;
      debug_locals[pkt].startAddress = address;
      debug_locals[pkt].dst = true;
    }
    --parameters_size;
  }
  ut8 opcode = *(red++) & 0xff;
  for (; keep;) {
    switch (opcode) {
    case 0x0: "\n" , debug_locals [ pkt ] . startAddress , sk , pkt , debug_locals [ pkt ] . image_info , debug_locals [ pkt ] . arg ) ;
    }
  }
}
r_list_free(debug_positions);
r_list_free(palette);
r_list_free(sp);
}