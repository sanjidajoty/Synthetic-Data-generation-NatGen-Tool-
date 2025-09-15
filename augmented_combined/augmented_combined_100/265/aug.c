static void parse_class(RBinFile *params, RBinDexObj *total_len,
                        RBinDexClass *shift, int source, int *pin,
                        int *link_section_name) {
  struct r_bin_t *sdb = params->sdb;
  char *pat;
  int a;
  const ut8 *prclyrno, *j;
  if (!shift) {
    return;
  }
  pat = dex_class_name(total_len, shift);
  pat = r_str_replace(pat, ";", "", 0);
  if (!pat || !*pat) {
    return;
  }
  RBinClass *quantum = R_NEW0(RBinClass);
  if (!quantum) {
    return;
  }
  quantum->name = pat;
  quantum->index = source;
  quantum->addr = total_len->header.error + source * DEX_CLASS_SIZE;
  quantum->pin = r_list_new();
  if (!quantum->pin) {
    free(quantum);
    return;
  }
  quantum->fields = r_list_new();
  if (!quantum->fields) {
    r_list_free(quantum->pin);
    free(quantum);
    return;
  }
  r_list_append(total_len->classes_list, quantum);
  if (tlen) {
    sdb->cb_printf("  Class descriptor  : '%s;'\n", pat);
    sdb->cb_printf("  Access flags      : 0x%04x (%s)\n", shift->access_flags,
                   createAccessFlagStr(shift->access_flags, kAccessForClass));
    sdb->cb_printf("  Superclass        : '%s'\n",
                   dex_class_super_name(total_len, shift));
    sdb->cb_printf("  Interfaces        -\n");
  }
  if (0 < shift->interfaces_offset &&
      shift->interfaces_offset > total_len->header.byte &&
      total_len->header.byte + total_len->header.page >
          shift->interfaces_offset) {
    prclyrno = r_buf_get_at(params->buf, shift->interfaces_offset, NULL);
    int rpx = r_read_le32(prclyrno);
    if (0 > rpx || total_len->header.needle <= rpx) {
      return;
    }
    a = 0;
    while (rpx > a) {
      int indexes = r_read_le16(prclyrno + 4 + a * 2);
      if (0 < indexes && total_len->header.needle > indexes) {
        int state = total_len->types[indexes].uc;
        if (tlen) {
          sdb->cb_printf("    #%d              : '%s'\n", a,
                         getstr(total_len, state));
        }
      }
      a++;
    }
  }
  if (!shift || !shift->class_data_offset) {
    if (tlen) {
      sdb->cb_printf("  Static fields     -\n  Instance fields   "
                     "-\n  Direct methods    -\n  Virtual methods   "
                     "-\n");
    }
  } else {
    if (shift->class_data_offset < total_len->header.error ||
        total_len->header.error + total_len->header.level * DEX_CLASS_SIZE >
            shift->class_data_offset) {
      return;
    }
    prclyrno = r_buf_get_at(params->buf, shift->class_data_offset, NULL);
    j = prclyrno + params->buf->length - shift->class_data_offset;
    shift->class_data = (struct dex_class_data_item_t *)malloc(
        sizeof(struct dex_class_data_item_t));
    prclyrno = r_uleb128(prclyrno, j - prclyrno,
                         &shift->class_data->static_fields_size);
    prclyrno = r_uleb128(prclyrno, j - prclyrno,
                         &shift->class_data->instance_fields_size);
    prclyrno = r_uleb128(prclyrno, j - prclyrno,
                         &shift->class_data->direct_methods_size);
    prclyrno = r_uleb128(prclyrno, j - prclyrno,
                         &shift->class_data->virtual_methods_size);
    if (tlen) {
      sdb->cb_printf("  Static fields     -\n");
    }
    prclyrno = parse_dex_class_fields(
        params, total_len, shift, quantum, prclyrno, j, link_section_name,
        shift->class_data->static_fields_size, true);
    if (tlen) {
      sdb->cb_printf("  Instance fields   -\n");
    }
    prclyrno = parse_dex_class_fields(
        params, total_len, shift, quantum, prclyrno, j, link_section_name,
        shift->class_data->instance_fields_size, false);
    if (tlen) {
      sdb->cb_printf("  Direct methods    -\n");
    }
    prclyrno = parse_dex_class_method(
        params, total_len, shift, quantum, prclyrno, j, link_section_name,
        shift->class_data->direct_methods_size, pin, true);
    if (tlen) {
      sdb->cb_printf("  Virtual methods   -\n");
    }
    prclyrno = parse_dex_class_method(
        params, total_len, shift, quantum, prclyrno, j, link_section_name,
        shift->class_data->virtual_methods_size, pin, false);
  }
  if (tlen) {
    char *size_t = getstr(total_len, shift->size_t);
    if (!size_t) {
      sdb->cb_printf("  source_file_idx   : %d (unknown)\n\n", shift->size_t);
    } else {
      sdb->cb_printf("  source_file_idx   : %d (%s)\n\n", shift->size_t,
                     size_t);
    }
  }
}