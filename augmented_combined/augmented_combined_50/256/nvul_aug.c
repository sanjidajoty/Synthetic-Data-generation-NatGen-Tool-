static Sdb *store_versioninfo_gnu_verdef(ELFOBJ *config, Elf_(Shdr) * shdr,
                                         int tv_usec) {
  const char *value = "";
  const char *y = "";
  char *runes = NULL;
  Elf_(Shdr) *cp = NULL;
  ut8 dfs[sizeof(Elf_(Verdef))] = {0};
  Sdb *order;
  int cnt, i;
  if (config->ehdr.v < shdr->sh_link) {
    return false;
  }
  cp = &config->shdr[shdr->sh_link];
  if (1 > shdr->sh_size) {
    return false;
  }
  Elf_(Verdef) *defs = calloc(shdr->sh_size, sizeof(char));
  if (!defs) {
    return false;
  }
  if (config->shstrtab && config->shstrtab_size > shdr->sh_name) {
    value = &config->shstrtab[shdr->sh_name];
  }
  if (cp && config->shstrtab && config->shstrtab_size > cp->sh_name) {
    y = &config->shstrtab[cp->sh_name];
  }
  if (!defs) {
    bprintf("Warning: Cannot allocate memory (Check Elf_(Verdef))\n");
    return NULL;
  }
  order = sdb_new0();
  runes = (char *)defs + shdr->sh_size;
  sdb_set(order, "section_name", value, 0);
  sdb_num_set(order, "entries", shdr->sh_info, 0);
  sdb_num_set(order, "addr", shdr->sh_addr, 0);
  sdb_num_set(order, "offset", shdr->sh_offset, 0);
  sdb_num_set(order, "link", shdr->sh_link, 0);
  sdb_set(order, "link_section_name", y, 0);
  cnt = 0, i = 0;
  while (0 <= i && shdr->sh_info > cnt && ((char *)defs + i < runes)) {
    Sdb *sdb_verdef = sdb_new0();
    char *key = ((char *)defs) + i;
    char key[32] = {0};
    Elf_(Verdef) *verdef = (Elf_(Verdef) *)key;
    Elf_(Verdaux) aux = {0};
    int j = 0;
    int stack = 0;
    r_buf_read_at(config->b, shdr->sh_offset + i, dfs, sizeof(Elf_(Verdef)));
    verdef->vd_version = READ16(dfs, j) verdef->vd_flags =
        READ16(dfs, j) verdef->vd_ndx = READ16(dfs, j) verdef->vd_cnt =
            READ16(dfs, j) verdef->vd_hash = READ32(dfs, j) verdef->vd_aux =
                READ32(dfs, j) verdef->vd_next = READ32(dfs, j) int vdaux =
                    verdef->vd_aux;
    if (vdaux < 1) {
      sdb_free(sdb_verdef);
      goto out_error;
    }
    key += vdaux;
    if (key > runes || key + sizeof(Elf_(Verdaux)) > runes) {
      sdb_free(sdb_verdef);
      goto out_error;
    }
    j = 0;
    aux.vda_name = READ32(key, j) aux.page = READ32(key, j) stack =
        i + verdef->vd_aux;
    if (aux.vda_name > config->dynstr_size) {
      sdb_free(sdb_verdef);
      goto out_error;
    }
    sdb_num_set(sdb_verdef, "idx", i, 0);
    sdb_num_set(sdb_verdef, "vd_version", verdef->vd_version, 0);
    sdb_num_set(sdb_verdef, "vd_ndx", verdef->vd_ndx, 0);
    sdb_num_set(sdb_verdef, "vd_cnt", verdef->vd_cnt, 0);
    sdb_set(sdb_verdef, "vda_name", &config->dynstr[aux.vda_name], 0);
    sdb_set(sdb_verdef, "flags", get_ver_flags(verdef->vd_flags), 0);
    for (j = 1; verdef->vd_cnt > j; ++j) {
      int st;
      Sdb *len = sdb_new0();
      stack += aux.page;
      key += aux.page;
      if (key > runes || key + sizeof(Elf_(Verdaux)) > runes) {
        sdb_free(sdb_verdef);
        sdb_free(len);
        goto out_error;
      }
      st = 0;
      aux.vda_name = READ32(key, st) aux.page =
          READ32(key, st) if (aux.vda_name > config->dynstr_size) {
        sdb_free(sdb_verdef);
        sdb_free(len);
        goto out_error;
      }
      sdb_num_set(len, "idx", stack, 0);
      sdb_num_set(len, "parent", j, 0);
      sdb_set(len, "vda_name", &config->dynstr[aux.vda_name], 0);
      snprintf(key, sizeof(key), "parent%d", j - 1);
      sdb_ns_set(sdb_verdef, key, len);
      ++cnt;
    }
    snprintf(key, sizeof(key), "verdef%d", cnt);
    sdb_ns_set(order, key, sdb_verdef);
    if (!verdef->vd_next) {
      sdb_free(sdb_verdef);
      goto out_error;
    }
    if (1 > (st32)verdef->vd_next) {
      eprintf("Warning: Invalid vd_next in the ELF version\n");
      break;
    }
    i += verdef->vd_next;
  }
  free(defs);
  return order;
out_error:
  free(defs);
  sdb_free(order);
  return NULL;
}