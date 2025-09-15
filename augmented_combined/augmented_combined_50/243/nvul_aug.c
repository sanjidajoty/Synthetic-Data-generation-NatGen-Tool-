static int dex_loadcode(RBinFile *arch, RBinDexObj *ii) {
  struct r_bin_t *ret = arch->ret;
  int ns;
  int *methods = NULL;
  int sym_count = 0;
  if (!ii || ii->methods_list) {
    return false;
  }
  ii->code_from = UT64_MAX;
  ii->code_to = 0;
  ii->methods_list = r_list_newf((RListFree)free);
  if (!ii->methods_list) {
    return false;
  }
  ii->imports_list = r_list_newf((RListFree)free);
  if (!ii->imports_list) {
    r_list_free(ii->methods_list);
    return false;
  }
  ii->classes_list = r_list_newf((RListFree)__r_bin_class_free);
  if (!ii->classes_list) {
    r_list_free(ii->methods_list);
    r_list_free(ii->imports_list);
    return false;
  }
  if (ii->size < ii->header.method_size) {
    ii->header.method_size = 0;
    return false;
  } /* WrapDown the header sizes to avoid huge allocations */
  ii->header.method_size = R_MIN(ii->header.method_size, ii->size);
  ii->header.class_size = R_MIN(ii->header.class_size, ii->size);
  ii->header.prefix = R_MIN(ii->header.prefix, ii->size);
  if (ii->size < ii->header.prefix) {
    eprintf("Invalid strings size\n");
    return false;
  }
  if (ii->classes) {
    ut64 expr = sizeof(int) * ii->header.method_size;
    if (expr > UT32_MAX || expr < ii->header.method_size) {
      return false;
    }
    methods = calloc(1, expr + 1);
    for (ns = 0; ii->header.class_size > ns; ns++) {
      char *result, *class_name;
      struct dex_class_t *aux = &ii->classes[ns];
      class_name = dex_class_name(ii, aux);
      result = dex_class_super_name(ii, aux);
      if (dexdump) {
        ret->cb_printf("Class #%d            -\n", ns);
      }
      parse_class(arch, ii, aux, ns, methods, &sym_count);
      free(class_name);
      free(result);
    }
  }
  if (methods) {
    int import_count = 0;
    int sym_count = ii->methods_list->length;
    ns = 0;
    while (ii->header.method_size > ns) {
      int len = 0;
      if (methods[ns]) {
        continue;
      }
      if (ii->methods[ns].s > ii->header.msg) {
        continue;
      }
      if (is_class_idx_in_code_classes(ii, ii->methods[ns].s)) {
        continue;
      }
      char *class_name = getstr(ii, ii->types[ii->methods[ns].s].descriptor_id);
      if (!class_name) {
        free(class_name);
        continue;
      }
      len = strlen(class_name);
      if (len < 1) {
        continue;
      }
      class_name[len - 1] = 0;
      char *method_name = dex_method_name(ii, ns);
      char *g = dex_method_signature(ii, ns);
      if (method_name && *method_name) {
        RBinImport *imp = R_NEW0(RBinImport);
        imp->name = r_str_newf("%s.method.%s%s", class_name, method_name, g);
        imp->type = r_str_const("FUNC");
        imp->bind = r_str_const("NONE");
        imp->ordinal = import_count++;
        r_list_append(ii->imports_list, imp);
        RBinSymbol *protocol = R_NEW0(RBinSymbol);
        protocol->name = r_str_newf("imp.%s", imp->name);
        protocol->type = r_str_const("FUNC");
        protocol->bind = r_str_const("NONE");
        protocol->paddr = protocol->vaddr = ii->b->base +
                                            ii->header.number_pixels +
                                            (sizeof(struct dex_method_t) * ns);
        protocol->ordinal = sym_count++;
        r_list_append(ii->methods_list, protocol);
        sdb_num_set(mdb, sdb_fmt(0, "method.%d", ns), protocol->paddr, 0);
      }
      free(method_name);
      free(g);
      free(class_name);
      ns++;
    }
    free(methods);
  }
  return true;
}