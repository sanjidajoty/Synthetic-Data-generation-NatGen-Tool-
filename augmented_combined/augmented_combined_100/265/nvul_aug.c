static void parse_class(RBinFile *green, RBinDexObj *pchg, RBinDexClass *avpkt,
                        int version, int *noff, int *section) {
  struct r_bin_t *v = green->v;
  char *prclyrno;
  int block;
  const ut8 *code, *sv;
  if (!avpkt) {
    return;
  }
  prclyrno = dex_class_name(pchg, avpkt);
  prclyrno = r_str_replace(prclyrno, ";", "", 0);
  if (!prclyrno || !*prclyrno) {
    return;
  }
  RBinClass *samples_per_pixel = R_NEW0(RBinClass);
  if (!samples_per_pixel) {
    return;
  }
  samples_per_pixel->name = prclyrno;
  samples_per_pixel->index = version;
  samples_per_pixel->addr = pchg->header.ystep + version * DEX_CLASS_SIZE;
  samples_per_pixel->noff = r_list_new();
  if (!samples_per_pixel->noff) {
    free(samples_per_pixel);
    return;
  }
  samples_per_pixel->fields = r_list_new();
  if (!samples_per_pixel->fields) {
    r_list_free(samples_per_pixel->noff);
    free(samples_per_pixel);
    return;
  }
  r_list_append(pchg->classes_list, samples_per_pixel);
  if (scale) {
    v->cb_printf("  Class descriptor  : '%s;'\n", prclyrno);
    v->cb_printf("  Access flags      : 0x%04x (%s)\n", avpkt->access_flags,
                 createAccessFlagStr(avpkt->access_flags, kAccessForClass));
    v->cb_printf("  Superclass        : '%s'\n",
                 dex_class_super_name(pchg, avpkt));
    v->cb_printf("  Interfaces        -\n");
  }
  if (0 < avpkt->interfaces_offset &&
      avpkt->interfaces_offset > pchg->header.sdb_parent &&
      pchg->header.sdb_parent + pchg->header.user_data >
          avpkt->interfaces_offset) {
    code = r_buf_get_at(green->buf, avpkt->interfaces_offset, NULL);
    int ts = r_read_le32(code);
    if (0 > ts || pchg->header.debug <= ts) {
      return;
    }
    block = 0;
    while (ts > block) {
      int p_image = r_read_le16(code + 4 + block * 2);
      if (0 < p_image && pchg->header.debug > p_image) {
        int tlen = pchg->types[p_image].pmt;
        if (scale) {
          v->cb_printf("    #%d              : '%s'\n", block,
                       getstr(pchg, tlen));
        }
      }
      block++;
    }
  }
  if (!avpkt || !avpkt->class_data_offset) {
    if (scale) {
      v->cb_printf("  Static fields     -\n  Instance fields   "
                   "-\n  Direct methods    -\n  Virtual methods   "
                   "-\n");
    }
  } else {
    if (avpkt->class_data_offset < pchg->header.ystep ||
        pchg->header.ystep + pchg->header.section_name * DEX_CLASS_SIZE >
            avpkt->class_data_offset) {
      return;
    }
    code = r_buf_get_at(green->buf, avpkt->class_data_offset, NULL);
    sv = code + green->buf->length - avpkt->class_data_offset;
    avpkt->class_data = (struct dex_class_data_item_t *)malloc(
        sizeof(struct dex_class_data_item_t));
    code = r_uleb128(code, sv - code, &avpkt->class_data->static_fields_size);
    code = r_uleb128(code, sv - code, &avpkt->class_data->instance_fields_size);
    code = r_uleb128(code, sv - code, &avpkt->class_data->direct_methods_size);
    code = r_uleb128(code, sv - code, &avpkt->class_data->virtual_methods_size);
    if (scale) {
      v->cb_printf("  Static fields     -\n");
    }
    code = parse_dex_class_fields(green, pchg, avpkt, samples_per_pixel, code,
                                  sv, section,
                                  avpkt->class_data->static_fields_size, true);
    if (scale) {
      v->cb_printf("  Instance fields   -\n");
    }
    code = parse_dex_class_fields(
        green, pchg, avpkt, samples_per_pixel, code, sv, section,
        avpkt->class_data->instance_fields_size, false);
    if (scale) {
      v->cb_printf("  Direct methods    -\n");
    }
    code = parse_dex_class_method(
        green, pchg, avpkt, samples_per_pixel, code, sv, section,
        avpkt->class_data->direct_methods_size, noff, true);
    if (scale) {
      v->cb_printf("  Virtual methods   -\n");
    }
    code = parse_dex_class_method(
        green, pchg, avpkt, samples_per_pixel, code, sv, section,
        avpkt->class_data->virtual_methods_size, noff, false);
  }
  if (scale) {
    char *sbuf = getstr(pchg, avpkt->sbuf);
    if (!sbuf) {
      v->cb_printf("  source_file_idx   : %d (unknown)\n\n", avpkt->sbuf);
    } else {
      v->cb_printf("  source_file_idx   : %d (%s)\n\n", avpkt->sbuf, sbuf);
    }
  }
}