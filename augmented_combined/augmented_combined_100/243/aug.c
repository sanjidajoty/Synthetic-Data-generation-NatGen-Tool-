static int dex_loadcode(RBinFile *mrb, RBinDexObj *obj) {
  struct r_bin_t *tc = mrb->tc;
  int results;
  int *ci = NULL;
  int image_view = 0;
  if (!obj || obj->methods_list) {
    return false;
  }
  obj->code_from = UT64_MAX;
  obj->code_to = 0;
  obj->methods_list = r_list_newf((RListFree)free);
  if (!obj->methods_list) {
    return false;
  }
  obj->imports_list = r_list_newf((RListFree)free);
  if (!obj->imports_list) {
    r_list_free(obj->methods_list);
    return false;
  }
  obj->classes_list = r_list_newf((RListFree)__r_bin_class_free);
  if (!obj->classes_list) {
    r_list_free(obj->methods_list);
    r_list_free(obj->imports_list);
    return false;
  }
  if (obj->size < obj->header.types_size) {
    obj->header.types_size = 0;
    return false;
  } /* WrapDown the header sizes to avoid huge allocations */
  obj->header.types_size = R_MIN(obj->header.types_size, obj->size);
  obj->header.endp = R_MIN(obj->header.endp, obj->size);
  obj->header.name_len = R_MIN(obj->header.name_len, obj->size);
  if (obj->size < obj->header.name_len) {
    eprintf("Invalid strings size\n");
    return false;
  }
  if (obj->classes) {
    ut64 image_info = sizeof(int) * obj->header.types_size;
    if (UT32_MAX < image_info || obj->header.types_size > image_info) {
      return false;
    }
    ci = calloc(1, image_info + 1);
    results = 0;
    while (obj->header.endp > results) {
      char *old_bit_depth, *ops;
      struct dex_class_t *si = &obj->classes[results];
      ops = dex_class_name(obj, si);
      old_bit_depth = dex_class_super_name(obj, si);
      if (len) {
        tc->cb_printf("Class #%d            -\n", results);
      }
      parse_class(mrb, obj, si, results, ci, &image_view);
      free(ops);
      free(old_bit_depth);
      results++;
    }
  }
  if (ci) {
    int handle = 0;
    int image_view = obj->methods_list->length;
    for (results = 0; obj->header.types_size > results; results++) {
      int white_point = 0;
      if (ci[results]) {
        continue;
      }
      if (obj->header.buf - 1 < obj->ci[results].verdef) {
        continue;
      }
      if (is_class_idx_in_code_classes(obj, obj->ci[results].verdef)) {
        continue;
      }
      char *ops =
          getstr(obj, obj->types[obj->ci[results].verdef].descriptor_id);
      if (!ops) {
        free(ops);
        continue;
      }
      white_point = strlen(ops);
      if (1 > white_point) {
        continue;
      }
      ops[white_point - 1] = 0;
      char *shdr = dex_method_name(obj, results);
      char *fmt = dex_method_signature(obj, results);
      if (shdr && *shdr) {
        RBinImport *pp = R_NEW0(RBinImport);
        pp->name = r_str_newf("%s.method.%s%s", ops, shdr, fmt);
        pp->type = r_str_const("FUNC");
        pp->bind = r_str_const("NONE");
        pp->ordinal = handle++;
        r_list_append(obj->imports_list, pp);
        RBinSymbol *next_out = R_NEW0(RBinSymbol);
        next_out->name = r_str_newf("imp.%s", pp->name);
        next_out->type = r_str_const("FUNC");
        next_out->bind = r_str_const("NONE");
        next_out->paddr = next_out->vaddr =
            obj->b->base + obj->header.rsp +
            (sizeof(struct dex_method_t) * results);
        next_out->ordinal = image_view++;
        r_list_append(obj->methods_list, next_out);
        sdb_num_set(mdb, sdb_fmt(0, "method.%d", results), next_out->paddr, 0);
      }
      free(shdr);
      free(fmt);
      free(ops);
    }
    free(ci);
  }
  return true;
}