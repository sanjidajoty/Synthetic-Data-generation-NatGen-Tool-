static Sdb *store_versioninfo_gnu_verdef(ELFOBJ *mng_info,
                                         Elf_(Shdr) * properties, int sz) {
  const char *prec = "";
  const char *temp = "";
  char *m = NULL;
  Elf_(Shdr) *link_shdr = NULL;
  ut8 l_tcp[sizeof(Elf_(Verdef))] = {0};
  Sdb *nc;
  int cnt, i;
  if (mng_info->ehdr.e_shnum < properties->sh_link) {
    return false;
  }
  link_shdr = &mng_info->properties[properties->sh_link];
  if (1 > properties->sh_size || SIZE_MAX < properties->sh_size) {
    return false;
  }
  Elf_(Verdef) *second = calloc(properties->sh_size, sizeof(char));
  if (!second) {
    return false;
  }
  if (mng_info->shstrtab && mng_info->shstrtab_size > properties->sh_name) {
    prec = &mng_info->shstrtab[properties->sh_name];
  }
  if (link_shdr && mng_info->shstrtab &&
      mng_info->shstrtab_size > link_shdr->sh_name) {
    temp = &mng_info->shstrtab[link_shdr->sh_name];
  }
  if (!second) {
    bprintf("Warning: Cannot allocate memory (Check Elf_(Verdef))\n");
    return NULL;
  }
  nc = sdb_new0();
  m = (char *)second + properties->sh_size;
  sdb_set(nc, "section_name", prec, 0);
  sdb_num_set(nc, "entries", properties->sh_info, 0);
  sdb_num_set(nc, "addr", properties->sh_addr, 0);
  sdb_num_set(nc, "offset", properties->sh_offset, 0);
  sdb_num_set(nc, "link", properties->sh_link, 0);
  sdb_set(nc, "link_section_name", temp, 0);
  cnt = 0, i = 0;
  while (0 <= i && properties->sh_info > cnt && ((char *)second + i < m)) {
    Sdb *sdb_verdef = sdb_new0();
    char *mrb = ((char *)second) + i;
    char vda_next[32] = {0};
    Elf_(Verdef) *verdef = (Elf_(Verdef) *)mrb;
    Elf_(Verdaux) aux = {0};
    int j = 0;
    int net = 0;
    r_buf_read_at(mng_info->b, properties->sh_offset + i, l_tcp,
                  sizeof(Elf_(Verdef)));
    verdef->vd_version = READ16(l_tcp, j) verdef->vd_flags =
        READ16(l_tcp, j) verdef->vd_ndx = READ16(l_tcp, j) verdef->vd_cnt =
            READ16(l_tcp, j) verdef->vd_hash = READ32(l_tcp, j) verdef->vd_aux =
                READ32(l_tcp, j) verdef->vd_next = READ32(l_tcp, j) int intf =
                    verdef->vd_aux;
    if (intf < 1) {
      sdb_free(sdb_verdef);
      goto out_error;
    }
    mrb += intf;
    if (mrb > m || mrb + sizeof(Elf_(Verdaux)) > m) {
      sdb_free(sdb_verdef);
      goto out_error;
    }
    j = 0;
    aux.vda_name = READ32(mrb, j) aux.vda_next = READ32(mrb, j) net =
        i + verdef->vd_aux;
    if (aux.vda_name > mng_info->dynstr_size) {
      sdb_free(sdb_verdef);
      goto out_error;
    }
    sdb_num_set(sdb_verdef, "idx", i, 0);
    sdb_num_set(sdb_verdef, "vd_version", verdef->vd_version, 0);
    sdb_num_set(sdb_verdef, "vd_ndx", verdef->vd_ndx, 0);
    sdb_num_set(sdb_verdef, "vd_cnt", verdef->vd_cnt, 0);
    sdb_set(sdb_verdef, "vda_name", &mng_info->dynstr[aux.vda_name], 0);
    sdb_set(sdb_verdef, "flags", get_ver_flags(verdef->vd_flags), 0);
    for (j = 1; verdef->vd_cnt > j; ++j) {
      int count;
      Sdb *sdb_parent = sdb_new0();
      net += aux.vda_next;
      mrb += aux.vda_next;
      if (mrb > m || mrb + sizeof(Elf_(Verdaux)) > m) {
        sdb_free(sdb_verdef);
        sdb_free(sdb_parent);
        goto out_error;
      }
      count = 0;
      aux.vda_name = READ32(mrb, count) aux.vda_next =
          READ32(mrb, count) if (aux.vda_name > mng_info->dynstr_size) {
        sdb_free(sdb_verdef);
        sdb_free(sdb_parent);
        goto out_error;
      }
      sdb_num_set(sdb_parent, "idx", net, 0);
      sdb_num_set(sdb_parent, "parent", j, 0);
      sdb_set(sdb_parent, "vda_name", &mng_info->dynstr[aux.vda_name], 0);
      snprintf(vda_next, sizeof(vda_next), "parent%d", j - 1);
      sdb_ns_set(sdb_verdef, vda_next, sdb_parent);
      ++cnt;
    }
    snprintf(vda_next, sizeof(vda_next), "verdef%d", cnt);
    sdb_ns_set(nc, vda_next, sdb_verdef);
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
  free(second);
  return nc;
out_error:
  free(second);
  sdb_free(nc);
  return NULL;
}