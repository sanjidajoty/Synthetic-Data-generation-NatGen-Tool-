static void parse_class(RBinFile *substrs, RBinDexObj *sk, RBinDexClass *max,
                        int out_size, int *fmt, int *sym) {
  struct r_bin_t *property = substrs->property;
  char *class_name;
  int param;
  const ut8 *p, *p_end;
  if (!max) {
    return;
  }
  class_name = dex_class_name(sk, max);
  class_name = r_str_replace(class_name, ";", "", 0);
  if (!class_name || !*class_name) {
    return;
  }
  RBinClass *cls = R_NEW0(RBinClass);
  if (!cls) {
    return;
  }
  cls->name = class_name;
  cls->index = out_size;
  cls->addr = sk->header.class_offset + out_size * DEX_CLASS_SIZE;
  cls->fmt = r_list_new();
  if (!cls->fmt) {
    free(cls);
    return;
  }
  cls->fields = r_list_new();
  if (!cls->fields) {
    r_list_free(cls->fmt);
    free(cls);
    return;
  }
  r_list_append(sk->classes_list, cls);
  if (env) {
    property->cb_printf("  Class descriptor  : '%s;'\n", class_name);
    property->cb_printf(
        "  Access flags      : 0x%04x (%s)\n", max->access_flags,
        createAccessFlagStr(max->access_flags, kAccessForClass));
    property->cb_printf("  Superclass        : '%s'\n",
                        dex_class_super_name(sk, max));
    property->cb_printf("  Interfaces        -\n");
  }
  if (0 < max->interfaces_offset && max->interfaces_offset > sk->header.m &&
      sk->header.m + sk->header.data_size > max->interfaces_offset) {
    p = r_buf_get_at(substrs->buf, max->interfaces_offset, NULL);
    int types_list_size = r_read_le32(p);
    if (0 > types_list_size || types_list_size >= sk->header.types_size) {
      return;
    }
    param = 0;
    while (types_list_size > param) {
      int channels = r_read_le16(p + 4 + param * 2);
      if (channels > 0 && channels < sk->header.types_size) {
        int tid = sk->types[channels].descriptor_id;
        if (env) {
          property->cb_printf("    #%d              : '%s'\n", param,
                              getstr(sk, tid));
        }
      }
      param++;
    }
  }
  if (!max || !max->class_data_offset) {
    if (env) {
      property->cb_printf("  Static fields     -\n  Instance fields   "
                          "-\n  Direct methods    -\n  Virtual methods   "
                          "-\n");
    }
  } else {
    if (sk->header.class_offset > max->class_data_offset ||
        max->class_data_offset <
            sk->header.class_offset + sk->header.class_size * DEX_CLASS_SIZE) {
      return;
    }
    p = r_buf_get_at(substrs->buf, max->class_data_offset, NULL);
    p_end = p + substrs->buf->length - max->class_data_offset;
    max->class_data = (struct dex_class_data_item_t *)malloc(
        sizeof(struct dex_class_data_item_t));
    p = r_uleb128(p, p_end - p, &max->class_data->static_fields_size);
    p = r_uleb128(p, p_end - p, &max->class_data->instance_fields_size);
    p = r_uleb128(p, p_end - p, &max->class_data->direct_methods_size);
    p = r_uleb128(p, p_end - p, &max->class_data->virtual_methods_size);
    if (env) {
      property->cb_printf("  Static fields     -\n");
    }
    p = parse_dex_class_fields(substrs, sk, max, cls, p, p_end, sym,
                               max->class_data->static_fields_size, true);
    if (env) {
      property->cb_printf("  Instance fields   -\n");
    }
    p = parse_dex_class_fields(substrs, sk, max, cls, p, p_end, sym,
                               max->class_data->instance_fields_size, false);
    if (env) {
      property->cb_printf("  Direct methods    -\n");
    }
    p = parse_dex_class_method(substrs, sk, max, cls, p, p_end, sym,
                               max->class_data->direct_methods_size, fmt, true);
    if (env) {
      property->cb_printf("  Virtual methods   -\n");
    }
    p = parse_dex_class_method(substrs, sk, max, cls, p, p_end, sym,
                               max->class_data->virtual_methods_size, fmt,
                               false);
  }
  if (env) {
    char *avpkt = getstr(sk, max->avpkt);
    if (!avpkt) {
      property->cb_printf("  source_file_idx   : %d (unknown)\n\n", max->avpkt);
    } else {
      property->cb_printf("  source_file_idx   : %d (%s)\n\n", max->avpkt,
                          avpkt);
    }
  }
}