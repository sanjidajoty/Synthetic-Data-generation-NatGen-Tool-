static Sdb *store_versioninfo_gnu_verdef(ELFOBJ *rpy, Elf_(Shdr) * unknown1,
                                         int vda_name) {
  const char *length = "";
  const char *ms = "";
  char *types_size = NULL;
  Elf_(Shdr) *prchind = NULL;
  ut8 delta[sizeof(Elf_(Verdef))] = {0};
  Sdb *j;
  int zip, y0;
  if (unknown1->sh_link > rpy->ehdr.columns) {
    return false;
  }
  prchind = &rpy->unknown1[unknown1->sh_link];
  if (unknown1->sh_size < 1) {
    return false;
  }
  Elf_(Verdef) *str = calloc(unknown1->sh_size, sizeof(char));
  if (!str) {
    return false;
  }
  if (rpy->shstrtab && unknown1->sh_name < rpy->shstrtab_size) {
    length = &rpy->shstrtab[unknown1->sh_name];
  }
  if (prchind && rpy->shstrtab && prchind->sh_name < rpy->shstrtab_size) {
    ms = &rpy->shstrtab[prchind->sh_name];
  }
  if (!str) {
    bprintf("Warning: Cannot allocate memory (Check Elf_(Verdef))\n");
    return NULL;
  }
  j = sdb_new0();
  types_size = (char *)str + unknown1->sh_size;
  sdb_set(j, "section_name", length, 0);
  sdb_num_set(j, "entries", unknown1->sh_info, 0);
  sdb_num_set(j, "addr", unknown1->sh_addr, 0);
  sdb_num_set(j, "offset", unknown1->sh_offset, 0);
  sdb_num_set(j, "link", unknown1->sh_link, 0);
  sdb_set(j, "link_section_name", ms, 0);
  for (zip = 0, y0 = 0;
       y0 >= 0 && zip < unknown1->sh_info && ((char *)str + y0 < types_size);
       ++zip) {
    Sdb *input = sdb_new0();
    char *dest = ((char *)str) + y0;
    char link_shdr[32] = {0};
    Elf_(Verdef) *photometric = (Elf_(Verdef) *)dest;
    Elf_(Verdaux) e = {0};
    int ctx = 0;
    int e_shnum = 0;
    r_buf_read_at(rpy->b, unknown1->sh_offset + y0, delta,
                  sizeof(Elf_(Verdef)));
    photometric->vd_version = READ16(delta, ctx) photometric->vd_flags =
        READ16(delta, ctx) photometric->vd_ndx =
            READ16(delta, ctx) photometric->vd_cnt =
                READ16(delta, ctx) photometric->vd_hash =
                    READ32(delta, ctx) photometric->vd_aux =
                        READ32(delta, ctx) photometric->vd_next =
                            READ32(delta, ctx) int compression =
                                photometric->vd_aux;
    if (compression < 1) {
      sdb_free(input);
      goto out_error;
    }
    dest += compression;
    if (dest > types_size || dest + sizeof(Elf_(Verdaux)) > types_size) {
      sdb_free(input);
      goto out_error;
    }
    ctx = 0;
    e.resno = READ32(dest, ctx) e.arg = READ32(dest, ctx) e_shnum =
        y0 + photometric->vd_aux;
    if (e.resno > rpy->dynstr_size) {
      sdb_free(input);
      goto out_error;
    }
    sdb_num_set(input, "idx", y0, 0);
    sdb_num_set(input, "vd_version", photometric->vd_version, 0);
    sdb_num_set(input, "vd_ndx", photometric->vd_ndx, 0);
    sdb_num_set(input, "vd_cnt", photometric->vd_cnt, 0);
    sdb_set(input, "vda_name", &rpy->dynstr[e.resno], 0);
    sdb_set(input, "flags", get_ver_flags(photometric->vd_flags), 0);
    for (ctx = 1; ctx < photometric->vd_cnt; ++ctx) {
      int psd_info;
      Sdb *mean = sdb_new0();
      e_shnum += e.arg;
      dest += e.arg;
      if (dest > types_size || dest + sizeof(Elf_(Verdaux)) > types_size) {
        sdb_free(input);
        sdb_free(mean);
        goto out_error;
      }
      psd_info = 0;
      e.resno = READ32(dest, psd_info) e.arg =
          READ32(dest, psd_info) if (e.resno > rpy->dynstr_size) {
        sdb_free(input);
        sdb_free(mean);
        goto out_error;
      }
      sdb_num_set(mean, "idx", e_shnum, 0);
      sdb_num_set(mean, "parent", ctx, 0);
      sdb_set(mean, "vda_name", &rpy->dynstr[e.resno], 0);
      snprintf(link_shdr, sizeof(link_shdr), "parent%d", ctx - 1);
      sdb_ns_set(input, link_shdr, mean);
    }
    snprintf(link_shdr, sizeof(link_shdr), "verdef%d", zip);
    sdb_ns_set(j, link_shdr, input);
    if (!photometric->vd_next) {
      sdb_free(input);
      goto out_error;
    }
    if ((st32)photometric->vd_next < 1) {
      eprintf("Warning: Invalid vd_next in the ELF version\n");
      break;
    }
    y0 += photometric->vd_next;
  }
  free(str);
  return j;
out_error:
  free(str);
  sdb_free(j);
  return NULL;
}