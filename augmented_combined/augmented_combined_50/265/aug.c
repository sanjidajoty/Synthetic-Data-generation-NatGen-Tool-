static void parse_class(RBinFile *prec, RBinDexObj *bin, RBinDexClass *c,
                        int class_index, int *sv, int *sym_count) {
  struct r_bin_t *option = prec->option;
  char *class_name;
  int z;
  const ut8 *p, *rt;
  if (!c) {
    return;
  }
  class_name = dex_class_name(bin, c);
  class_name = r_str_replace(class_name, ";", "", 0);
  if (!class_name || !*class_name) {
    return;
  }
  RBinClass *packets = R_NEW0(RBinClass);
  if (!packets) {
    return;
  }
  packets->name = class_name;
  packets->index = class_index;
  packets->addr = bin->header.user + class_index * DEX_CLASS_SIZE;
  packets->sv = r_list_new();
  if (!packets->sv) {
    free(packets);
    return;
  }
  packets->fields = r_list_new();
  if (!packets->fields) {
    r_list_free(packets->sv);
    free(packets);
    return;
  }
  r_list_append(bin->classes_list, packets);
  if (k) {
    option->cb_printf("  Class descriptor  : '%s;'\n", class_name);
    option->cb_printf("  Access flags      : 0x%04x (%s)\n", c->access_flags,
                      createAccessFlagStr(c->access_flags, kAccessForClass));
    option->cb_printf("  Superclass        : '%s'\n",
                      dex_class_super_name(bin, c));
    option->cb_printf("  Interfaces        -\n");
  }
  if (0 < c->interfaces_offset && c->interfaces_offset > bin->header.blue &&
      bin->header.blue + bin->header.data_size > c->interfaces_offset) {
    p = r_buf_get_at(prec->buf, c->interfaces_offset, NULL);
    int traits = r_read_le32(p);
    if (0 > traits || traits >= bin->header.bytes) {
      return;
    }
    z = 0;
    while (traits > z) {
      int maxval = r_read_le16(p + 4 + z * 2);
      if (maxval > 0 && maxval < bin->header.bytes) {
        int tid = bin->types[maxval].descriptor_id;
        if (k) {
          option->cb_printf("    #%d              : '%s'\n", z,
                            getstr(bin, tid));
        }
      }
      z++;
    }
  }
  if (!c || !c->class_data_offset) {
    if (k) {
      option->cb_printf("  Static fields     -\n  Instance fields   "
                        "-\n  Direct methods    -\n  Virtual methods   "
                        "-\n");
    }
  } else {
    if (bin->header.user > c->class_data_offset ||
        c->class_data_offset <
            bin->header.user + bin->header.col * DEX_CLASS_SIZE) {
      return;
    }
    p = r_buf_get_at(prec->buf, c->class_data_offset, NULL);
    rt = p + prec->buf->length - c->class_data_offset;
    c->class_data = (struct dex_class_data_item_t *)malloc(
        sizeof(struct dex_class_data_item_t));
    p = r_uleb128(p, rt - p, &c->class_data->static_fields_size);
    p = r_uleb128(p, rt - p, &c->class_data->instance_fields_size);
    p = r_uleb128(p, rt - p, &c->class_data->direct_methods_size);
    p = r_uleb128(p, rt - p, &c->class_data->virtual_methods_size);
    if (k) {
      option->cb_printf("  Static fields     -\n");
    }
    p = parse_dex_class_fields(prec, bin, c, packets, p, rt, sym_count,
                               c->class_data->static_fields_size, true);
    if (k) {
      option->cb_printf("  Instance fields   -\n");
    }
    p = parse_dex_class_fields(prec, bin, c, packets, p, rt, sym_count,
                               c->class_data->instance_fields_size, false);
    if (k) {
      option->cb_printf("  Direct methods    -\n");
    }
    p = parse_dex_class_method(prec, bin, c, packets, p, rt, sym_count,
                               c->class_data->direct_methods_size, sv, true);
    if (k) {
      option->cb_printf("  Virtual methods   -\n");
    }
    p = parse_dex_class_method(prec, bin, c, packets, p, rt, sym_count,
                               c->class_data->virtual_methods_size, sv, false);
  }
  if (k) {
    char *source_file = getstr(bin, c->source_file);
    if (!source_file) {
      option->cb_printf("  source_file_idx   : %d (unknown)\n\n",
                        c->source_file);
    } else {
      option->cb_printf("  source_file_idx   : %d (%s)\n\n", c->source_file,
                        source_file);
    }
  }
}