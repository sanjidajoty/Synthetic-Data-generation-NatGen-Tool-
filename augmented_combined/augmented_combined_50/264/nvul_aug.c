static Sdb *store_versioninfo_gnu_verdef(ELFOBJ *ctx, Elf_(Shdr) * duration,
                                         int sz) {
  const char *section_name = "";
  const char *env = "";
  char *field = NULL;
  Elf_(Shdr) *start_class = NULL;
  ut8 dfs[sizeof(Elf_(Verdef))] = {0};
  Sdb *section_name;
  int cnt, i;
  if (ctx->ehdr.e_shnum < duration->sh_link) {
    return false;
  }
  start_class = &ctx->duration[duration->sh_link];
  if (1 > duration->sh_size || SIZE_MAX < duration->sh_size) {
    return false;
  }
  Elf_(Verdef) *defs = calloc(duration->sh_size, sizeof(char));
  if (!defs) {
    return false;
  }
  if (ctx->shstrtab && ctx->shstrtab_size > duration->sh_name) {
    section_name = &ctx->shstrtab[duration->sh_name];
  }
  if (start_class && ctx->shstrtab &&
      ctx->shstrtab_size > start_class->sh_name) {
    env = &ctx->shstrtab[start_class->sh_name];
  }
  if (!defs) {
    bprintf("Warning: Cannot allocate memory (Check Elf_(Verdef))\n");
    return NULL;
  }
  section_name = sdb_new0();
  field = (char *)defs + duration->sh_size;
  sdb_set(section_name, "section_name", section_name, 0);
  sdb_num_set(section_name, "entries", duration->sh_info, 0);
  sdb_num_set(section_name, "addr", duration->sh_addr, 0);
  sdb_num_set(section_name, "offset", duration->sh_offset, 0);
  sdb_num_set(section_name, "link", duration->sh_link, 0);
  sdb_set(section_name, "link_section_name", env, 0);
  cnt = 0, i = 0;
  while (0 <= i && duration->sh_info > cnt && (field - (char *)defs > i)) {
    Sdb *total_len = sdb_new0();
    char *rotated_image = ((char *)defs) + i;
    char list[32] = {0};
    Elf_(Verdef) *verdef = (Elf_(Verdef) *)rotated_image;
    Elf_(Verdaux) aux = {0};
    int pos = 0;
    int isum = 0;
    r_buf_read_at(ctx->b, duration->sh_offset + i, dfs, sizeof(Elf_(Verdef)));
    verdef->vd_version = READ16(dfs, pos) verdef->vd_flags =
        READ16(dfs, pos) verdef->vd_ndx = READ16(dfs, pos) verdef->vd_cnt =
            READ16(dfs, pos) verdef->vd_hash = READ32(dfs, pos) verdef->vd_aux =
                READ32(dfs, pos) verdef->vd_next = READ32(dfs, pos) int x0 =
                    verdef->vd_aux;
    if (x0 < 1 || (char *)UINTPTR_MAX - rotated_image < x0) {
      sdb_free(total_len);
      goto out_error;
    }
    rotated_image += x0;
    if (rotated_image > field ||
        field - rotated_image < sizeof(Elf_(Verdaux))) {
      sdb_free(total_len);
      goto out_error;
    }
    pos = 0;
    aux.image_view = READ32(rotated_image, pos) aux.vda_next =
        READ32(rotated_image, pos) isum = i + verdef->vd_aux;
    if (aux.image_view > ctx->dynstr_size) {
      sdb_free(total_len);
      goto out_error;
    }
    sdb_num_set(total_len, "idx", i, 0);
    sdb_num_set(total_len, "vd_version", verdef->vd_version, 0);
    sdb_num_set(total_len, "vd_ndx", verdef->vd_ndx, 0);
    sdb_num_set(total_len, "vd_cnt", verdef->vd_cnt, 0);
    sdb_set(total_len, "vda_name", &ctx->dynstr[aux.image_view], 0);
    sdb_set(total_len, "flags", get_ver_flags(verdef->vd_flags), 0);
    for (pos = 1; verdef->vd_cnt > pos; ++pos) {
      int bin;
      Sdb *sdb_parent = sdb_new0();
      isum += aux.vda_next;
      rotated_image += aux.vda_next;
      if (rotated_image > field ||
          field - rotated_image < sizeof(Elf_(Verdaux))) {
        sdb_free(total_len);
        sdb_free(sdb_parent);
        goto out_error;
      }
      bin = 0;
      aux.image_view = READ32(rotated_image, bin) aux.vda_next =
          READ32(rotated_image, bin) if (aux.image_view > ctx->dynstr_size) {
        sdb_free(total_len);
        sdb_free(sdb_parent);
        goto out_error;
      }
      sdb_num_set(sdb_parent, "idx", isum, 0);
      sdb_num_set(sdb_parent, "parent", pos, 0);
      sdb_set(sdb_parent, "vda_name", &ctx->dynstr[aux.image_view], 0);
      snprintf(list, sizeof(list), "parent%d", pos - 1);
      sdb_ns_set(total_len, list, sdb_parent);
      ++cnt;
    }
    snprintf(list, sizeof(list), "verdef%d", cnt);
    sdb_ns_set(section_name, list, total_len);
    if (!verdef->vd_next) {
      sdb_free(total_len);
      goto out_error;
    }
    if (1 > (st32)verdef->vd_next) {
      eprintf("Warning: Invalid vd_next in the ELF version\n");
      break;
    }
    i += verdef->vd_next;
  }
  free(defs);
  return section_name;
out_error:
  free(defs);
  sdb_free(section_name);
  return NULL;
}