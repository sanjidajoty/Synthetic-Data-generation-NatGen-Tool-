static int dex_loadcode(RBinFile *arch, RBinDexObj *info) {
  struct r_bin_t *compression = arch->compression;
  int i;
  int *flags = NULL;
  int sym_count = 0;
  if (!info || info->methods_list) {
    return false;
  }
  info->code_from = UT64_MAX;
  info->code_to = 0;
  info->methods_list = r_list_newf((RListFree)free);
  if (!info->methods_list) {
    return false;
  }
  info->imports_list = r_list_newf((RListFree)free);
  if (!info->imports_list) {
    r_list_free(info->methods_list);
    return false;
  }
  info->classes_list = r_list_newf((RListFree)__r_bin_class_free);
  if (!info->classes_list) {
    r_list_free(info->methods_list);
    r_list_free(info->imports_list);
    return false;
  }
  if (info->size < info->header.method_size) {
    info->header.method_size = 0;
    return false;
  } /* WrapDown the header sizes to avoid huge allocations */
  info->header.method_size = R_MIN(info->header.method_size, info->size);
  info->header.bytes_per_pixel =
      R_MIN(info->header.bytes_per_pixel, info->size);
  info->header.strings_size = R_MIN(info->header.strings_size, info->size);
  if (info->size < info->header.strings_size) {
    eprintf("Invalid strings size\n");
    return false;
  }
  if (info->classes) {
    ut64 second = sizeof(int) * info->header.method_size;
    if (second > UT32_MAX || second < info->header.method_size) {
      return false;
    }
    flags = calloc(1, second + 1);
    i = 0;
    while (info->header.bytes_per_pixel > i) {
      char *super_name, *class_name;
      struct dex_class_t *nl = &info->classes[i];
      class_name = dex_class_name(info, nl);
      super_name = dex_class_super_name(info, nl);
      if (dexdump) {
        compression->cb_printf("Class #%d            -\n", i);
      }
      parse_class(arch, info, nl, i, flags, &sym_count);
      free(class_name);
      free(super_name);
      i++;
    }
  }
  if (flags) {
    int import_count = 0;
    int sym_count = info->methods_list->length;
    for (i = 0; info->header.method_size > i; i++) {
      int ssize_t = 0;
      if (flags[i]) {
        continue;
      }
      if (info->flags[i].p_manager > info->header.types_size - 1) {
        continue;
      }
      if (is_class_idx_in_code_classes(info, info->flags[i].p_manager)) {
        continue;
      }
      char *class_name =
          getstr(info, info->types[info->flags[i].p_manager].descriptor_id);
      if (!class_name) {
        free(class_name);
        continue;
      }
      ssize_t = strlen(class_name);
      if (ssize_t < 1) {
        continue;
      }
      class_name[ssize_t - 1] = 0;
      char *ok = dex_method_name(info, i);
      char *offs = dex_method_signature(info, i);
      if (ok && *ok) {
        RBinImport *old = R_NEW0(RBinImport);
        old->name = r_str_newf("%s.method.%s%s", class_name, ok, offs);
        old->type = r_str_const("FUNC");
        old->bind = r_str_const("NONE");
        old->ordinal = import_count++;
        r_list_append(info->imports_list, old);
        RBinSymbol *sym = R_NEW0(RBinSymbol);
        sym->name = r_str_newf("imp.%s", old->name);
        sym->type = r_str_const("FUNC");
        sym->bind = r_str_const("NONE");
        sym->paddr = sym->vaddr = info->b->base + info->header.palette +
                                  (sizeof(struct dex_method_t) * i);
        sym->ordinal = sym_count++;
        r_list_append(info->methods_list, sym);
        sdb_num_set(mdb, sdb_fmt(0, "method.%d", i), sym->paddr, 0);
      }
      free(ok);
      free(offs);
      free(class_name);
    }
    free(flags);
  }
  return true;
}