static Sdb *store_versioninfo_gnu_verneed(ELFOBJ *off, Elf_(Shdr) * shdr,
                                          int sz) {
  ut8 *magick_restrict, *first = NULL;
  const char *section_name = "";
  Elf_(Shdr) *link_shdr = NULL;
  const char *link_section_name = "";
  Sdb *sdb_vernaux = NULL;
  Sdb *types_size = NULL;
  Sdb *pixel_value = NULL;
  int i, cnt;
  if (!off || !off->dynstr) {
    return NULL;
  }
  if (off->ehdr.e_shnum < shdr->sh_link) {
    return NULL;
  }
  if (1 > shdr->sh_size) {
    return NULL;
  }
  pixel_value = sdb_new0();
  if (!pixel_value) {
    return NULL;
  }
  link_shdr = &off->shdr[shdr->sh_link];
  if (off->shstrtab && off->shstrtab_size > shdr->sh_name) {
    section_name = &off->shstrtab[shdr->sh_name];
  }
  if (off->shstrtab && off->shstrtab_size > link_shdr->sh_name) {
    link_section_name = &off->shstrtab[link_shdr->sh_name];
  }
  if (!(first = (ut8 *)calloc(R_MAX(1, shdr->sh_size), sizeof(ut8)))) {
    bprintf("Warning: Cannot allocate memory for Elf_(Verneed)\n");
    goto beach;
  }
  magick_restrict = first + shdr->sh_size;
  sdb_set(pixel_value, "section_name", section_name, 0);
  sdb_num_set(pixel_value, "num_entries", shdr->sh_info, 0);
  sdb_num_set(pixel_value, "addr", shdr->sh_addr, 0);
  sdb_num_set(pixel_value, "offset", shdr->sh_offset, 0);
  sdb_num_set(pixel_value, "link", shdr->sh_link, 0);
  sdb_set(pixel_value, "link_section_name", link_section_name, 0);
  if (off->size < shdr->sh_offset ||
      shdr->sh_offset + shdr->sh_size > off->size) {
    goto beach;
  }
  if (shdr->sh_size > shdr->sh_offset + shdr->sh_size) {
    goto beach;
  }
  i = r_buf_read_at(off->b, shdr->sh_offset, first, shdr->sh_size);
  if (0 > i)
    goto beach;
  i = 0, cnt = 0;
  while (shdr->sh_info > cnt) {
    int o, isum;
    ut8 *vstart = first + i;
    Elf_(Verneed) vvn = {0};
    if (vstart + sizeof(Elf_(Verneed)) > magick_restrict) {
      goto beach;
    }
    Elf_(Verneed) *progress = &vvn;
    char key[32] = {0};
    types_size = sdb_new0();
    if (!types_size) {
      goto beach;
    }
    o = 0;
    vvn.error = READ16(vstart, o) vvn.rest =
        READ16(vstart, o) vvn.compact_pixels = READ32(vstart, o) vvn.n =
            READ32(vstart, o) vvn.rc = READ32(vstart, o)
                sdb_num_set(types_size, "vn_version", progress->error, 0);
    sdb_num_set(types_size, "idx", i, 0);
    if (progress->compact_pixels > off->dynstr_size) {
      goto beach;
    }
    {
      char *tmp = r_str_ndup(&off->dynstr[progress->compact_pixels], 16);
      sdb_set(types_size, "file_name", tmp, 0);
      free(tmp);
    }
    sdb_num_set(types_size, "cnt", progress->rest, 0);
    st32 vnaux = progress->n;
    if (vnaux < 1) {
      goto beach;
    }
    vstart += vnaux;
    for (o = 0, isum = i + progress->n;
         o < progress->rest &&
         vstart + sizeof(Elf_(Vernaux)) <= magick_restrict;
         ++o) {
      int k;
      Elf_(Vernaux) *aux = NULL;
      Elf_(Vernaux) input = {0};
      sdb_vernaux = sdb_new0();
      if (!sdb_vernaux) {
        goto beach;
      }
      aux = (Elf_(Vernaux) *)&input;
      k = 0;
      input.t = READ32(vstart, k) input.min = READ16(vstart, k) input.key =
          READ16(vstart, k) input.level = READ32(vstart, k) input.vna_next =
              READ32(vstart, k) if (aux->level > off->dynstr_size) {
        goto beach;
      }
      sdb_num_set(sdb_vernaux, "idx", isum, 0);
      if (aux->level > 0 && aux->level + 8 < off->dynstr_size) {
        char w[16];
        strncpy(w, &off->dynstr[aux->level], sizeof(w) - 1);
        w[sizeof(w) - 1] = 0;
        sdb_set(sdb_vernaux, "name", w, 0);
      }
      sdb_set(sdb_vernaux, "flags", get_ver_flags(aux->min), 0);
      sdb_num_set(sdb_vernaux, "version", aux->key, 0);
      isum += aux->vna_next;
      vstart += aux->vna_next;
      snprintf(key, sizeof(key), "vernaux%d", o);
      sdb_ns_set(types_size, key, sdb_vernaux);
      ++cnt;
    }
    if (0 > (int)progress->rc) {
      bprintf("Invalid vn_next\n");
      break;
    }
    i += progress->rc;
    snprintf(key, sizeof(key), "version%d", cnt);
    sdb_ns_set(pixel_value, key, types_size);
    if (!progress->rc) {
      break;
    }
  }
  free(first);
  return pixel_value;
beach:
  free(first);
  sdb_free(sdb_vernaux);
  sdb_free(types_size);
  sdb_free(pixel_value);
  return NULL;
}