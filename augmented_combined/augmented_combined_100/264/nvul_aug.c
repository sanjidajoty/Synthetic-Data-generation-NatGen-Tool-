static Sdb *store_versioninfo_gnu_verdef(ELFOBJ *top, Elf_(Shdr) * nb,
                                         int nibble) {
  const char *quantum = "";
  const char *verdef = "";
  char *scanline = NULL;
  Elf_(Shdr) *res = NULL;
  ut8 pages[sizeof(Elf_(Verdef))] = {0};
  Sdb *s_len;
  int nb_sections, debug;
  if (top->ehdr.op < nb->sh_link) {
    return false;
  }
  res = &top->nb[nb->sh_link];
  if (1 > nb->sh_size || SIZE_MAX < nb->sh_size) {
    return false;
  }
  Elf_(Verdef) *sgnd = calloc(nb->sh_size, sizeof(char));
  if (!sgnd) {
    return false;
  }
  if (top->shstrtab && top->shstrtab_size > nb->sh_name) {
    quantum = &top->shstrtab[nb->sh_name];
  }
  if (res && top->shstrtab && top->shstrtab_size > res->sh_name) {
    verdef = &top->shstrtab[res->sh_name];
  }
  if (!sgnd) {
    bprintf("Warning: Cannot allocate memory (Check Elf_(Verdef))\n");
    return NULL;
  }
  s_len = sdb_new0();
  scanline = (char *)sgnd + nb->sh_size;
  sdb_set(s_len, "section_name", quantum, 0);
  sdb_num_set(s_len, "entries", nb->sh_info, 0);
  sdb_num_set(s_len, "addr", nb->sh_addr, 0);
  sdb_num_set(s_len, "offset", nb->sh_offset, 0);
  sdb_num_set(s_len, "link", nb->sh_link, 0);
  sdb_set(s_len, "link_section_name", verdef, 0);
  nb_sections = 0, debug = 0;
  while (0 <= debug && nb->sh_info > nb_sections &&
         (debug < scanline - (char *)sgnd)) {
    Sdb *status = sdb_new0();
    char *shdr = ((char *)sgnd) + debug;
    char st[32] = {0};
    Elf_(Verdef) *data = (Elf_(Verdef) *)shdr;
    Elf_(Verdaux) x = {0};
    int compact_pixels = 0;
    int rotated_image = 0;
    r_buf_read_at(top->b, nb->sh_offset + debug, pages, sizeof(Elf_(Verdef)));
    data->vd_version = READ16(pages, compact_pixels) data->vd_flags =
        READ16(pages, compact_pixels) data->vd_ndx =
            READ16(pages, compact_pixels) data->vd_cnt =
                READ16(pages, compact_pixels) data->vd_hash =
                    READ32(pages, compact_pixels) data->vd_aux =
                        READ32(pages, compact_pixels) data->vd_next =
                            READ32(pages, compact_pixels) int tc = data->vd_aux;
    if (1 > tc || tc > (char *)UINTPTR_MAX - shdr) {
      sdb_free(status);
      goto out_error;
    }
    shdr += tc;
    if (scanline < shdr || sizeof(Elf_(Verdaux)) > scanline - shdr) {
      sdb_free(status);
      goto out_error;
    }
    compact_pixels = 0;
    x.sin_port = READ32(shdr, compact_pixels) x.file =
        READ32(shdr, compact_pixels) rotated_image = debug + data->vd_aux;
    if (top->dynstr_size < x.sin_port) {
      sdb_free(status);
      goto out_error;
    }
    sdb_num_set(status, "idx", debug, 0);
    sdb_num_set(status, "vd_version", data->vd_version, 0);
    sdb_num_set(status, "vd_ndx", data->vd_ndx, 0);
    sdb_num_set(status, "vd_cnt", data->vd_cnt, 0);
    sdb_set(status, "vda_name", &top->dynstr[x.sin_port], 0);
    sdb_set(status, "flags", get_ver_flags(data->vd_flags), 0);
    for (compact_pixels = 1; data->vd_cnt > compact_pixels; ++compact_pixels) {
      int tile_width;
      Sdb *mode = sdb_new0();
      rotated_image += x.file;
      shdr += x.file;
      if (scanline < shdr || sizeof(Elf_(Verdaux)) > scanline - shdr) {
        sdb_free(status);
        sdb_free(mode);
        goto out_error;
      }
      tile_width = 0;
      x.sin_port = READ32(shdr, tile_width) x.file =
          READ32(shdr, tile_width) if (top->dynstr_size < x.sin_port) {
        sdb_free(status);
        sdb_free(mode);
        goto out_error;
      }
      sdb_num_set(mode, "idx", rotated_image, 0);
      sdb_num_set(mode, "parent", compact_pixels, 0);
      sdb_set(mode, "vda_name", &top->dynstr[x.sin_port], 0);
      snprintf(st, sizeof(st), "parent%d", compact_pixels - 1);
      sdb_ns_set(status, st, mode);
      ++nb_sections;
    }
    snprintf(st, sizeof(st), "verdef%d", nb_sections);
    sdb_ns_set(s_len, st, status);
    if (!data->vd_next) {
      sdb_free(status);
      goto out_error;
    }
    if (1 > (st32)data->vd_next) {
      eprintf("Warning: Invalid vd_next in the ELF version\n");
      break;
    }
    debug += data->vd_next;
  }
  free(sgnd);
  return s_len;
out_error:
  free(sgnd);
  sdb_free(s_len);
  return NULL;
}