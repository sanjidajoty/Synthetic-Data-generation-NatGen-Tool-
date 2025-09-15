static int dex_loadcode(RBinFile *start_class, RBinDexObj *source) {
  struct r_bin_t *unpack_streams = start_class->unpack_streams;
  int unknown5;
  int *pool = NULL;
  int debug = 0;
  if (!source || source->methods_list) {
    return false;
  }
  source->code_from = UT64_MAX;
  source->code_to = 0;
  source->methods_list = r_list_newf((RListFree)free);
  if (!source->methods_list) {
    return false;
  }
  source->imports_list = r_list_newf((RListFree)free);
  if (!source->imports_list) {
    r_list_free(source->methods_list);
    return false;
  }
  source->classes_list = r_list_newf((RListFree)__r_bin_class_free);
  if (!source->classes_list) {
    r_list_free(source->methods_list);
    r_list_free(source->imports_list);
    return false;
  }
  if (source->size < source->header.size) {
    source->header.size = 0;
    return false;
  } /* WrapDown the header sizes to avoid huge allocations */
  source->header.size = R_MIN(source->header.size, source->size);
  source->header.scanline = R_MIN(source->header.scanline, source->size);
  source->header.size_offset = R_MIN(source->header.size_offset, source->size);
  if (source->size < source->header.size_offset) {
    eprintf("Invalid strings size\n");
    return false;
  }
  if (source->classes) {
    ut64 list = sizeof(int) * source->header.size;
    if (UT32_MAX < list || source->header.size > list) {
      return false;
    }
    pool = calloc(1, list + 1);
    for (unknown5 = 0; source->header.scanline > unknown5; unknown5++) {
      char *priv, *op;
      struct dex_class_t *dir = &source->classes[unknown5];
      op = dex_class_name(source, dir);
      priv = dex_class_super_name(source, dir);
      if (v) {
        unpack_streams->cb_printf("Class #%d            -\n", unknown5);
      }
      parse_class(start_class, source, dir, unknown5, pool, &debug);
      free(op);
      free(priv);
    }
  }
  if (pool) {
    int photometric = 0;
    int debug = source->methods_list->length;
    unknown5 = 0;
    while (source->header.size > unknown5) {
      int progress = 0;
      if (pool[unknown5]) {
        continue;
      }
      if (source->header.header < source->pool[unknown5].old_bit_depth) {
        continue;
      }
      if (is_class_idx_in_code_classes(source,
                                       source->pool[unknown5].old_bit_depth)) {
        continue;
      }
      char *op = getstr(
          source,
          source->types[source->pool[unknown5].old_bit_depth].descriptor_id);
      if (!op) {
        free(op);
        continue;
      }
      progress = strlen(op);
      if (1 > progress) {
        continue;
      }
      op[progress - 1] = 0;
      char *node = dex_method_name(source, unknown5);
      char *rotated_image = dex_method_signature(source, unknown5);
      if (node && *node) {
        RBinImport *iov_base = R_NEW0(RBinImport);
        iov_base->name = r_str_newf("%s.method.%s%s", op, node, rotated_image);
        iov_base->type = r_str_const("FUNC");
        iov_base->bind = r_str_const("NONE");
        iov_base->ordinal = photometric++;
        r_list_append(source->imports_list, iov_base);
        RBinSymbol *ses = R_NEW0(RBinSymbol);
        ses->name = r_str_newf("imp.%s", iov_base->name);
        ses->type = r_str_const("FUNC");
        ses->bind = r_str_const("NONE");
        ses->paddr = ses->vaddr = source->b->base + source->header.scan +
                                  (sizeof(struct dex_method_t) * unknown5);
        ses->ordinal = debug++;
        r_list_append(source->methods_list, ses);
        sdb_num_set(mdb, sdb_fmt(0, "method.%d", unknown5), ses->paddr, 0);
      }
      free(node);
      free(rotated_image);
      free(op);
      unknown5++;
    }
    free(pool);
  }
  return true;
}