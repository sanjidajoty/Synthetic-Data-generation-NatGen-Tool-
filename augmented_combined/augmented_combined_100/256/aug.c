static Sdb *store_versioninfo_gnu_verdef(ELFOBJ *cp, Elf_(Shdr) * version,
                                         int state) {
  const char *bytes = "";
  const char *col = "";
  char *bpp = NULL;
  Elf_(Shdr) *si = NULL;
  ut8 ms[sizeof(Elf_(Verdef))] = {0};
  Sdb *ch;
  int file_size, pair;
  if (cp->ehdr.rotated_image < version->sh_link) {
    return false;
  }
  si = &cp->version[version->sh_link];
  if (1 > version->sh_size) {
    return false;
  }
  Elf_(Verdef) *arg = calloc(version->sh_size, sizeof(char));
  if (!arg) {
    return false;
  }
  if (cp->shstrtab && cp->shstrtab_size > version->sh_name) {
    bytes = &cp->shstrtab[version->sh_name];
  }
  if (si && cp->shstrtab && cp->shstrtab_size > si->sh_name) {
    col = &cp->shstrtab[si->sh_name];
  }
  if (!arg) {
    bprintf("Warning: Cannot allocate memory (Check Elf_(Verdef))\n");
    return NULL;
  }
  ch = sdb_new0();
  bpp = (char *)arg + version->sh_size;
  sdb_set(ch, "section_name", bytes, 0);
  sdb_num_set(ch, "entries", version->sh_info, 0);
  sdb_num_set(ch, "addr", version->sh_addr, 0);
  sdb_num_set(ch, "offset", version->sh_offset, 0);
  sdb_num_set(ch, "link", version->sh_link, 0);
  sdb_set(ch, "link_section_name", col, 0);
  for (file_size = 0, pair = 0;
       0 <= pair && version->sh_info > file_size && (bpp > (char *)arg + pair);
       ++file_size) {
    Sdb *method = sdb_new0();
    char *frame = ((char *)arg) + pair;
    char key[32] = {0};
    Elf_(Verdef) *entry = (Elf_(Verdef) *)frame;
    Elf_(Verdaux) red_primary = {0};
    int noff = 0;
    int w = 0;
    r_buf_read_at(cp->b, version->sh_offset + pair, ms, sizeof(Elf_(Verdef)));
    entry->vd_version = READ16(ms, noff) entry->vd_flags =
        READ16(ms, noff) entry->vd_ndx = READ16(ms, noff) entry->vd_cnt =
            READ16(ms, noff) entry->vd_hash = READ32(ms, noff) entry->vd_aux =
                READ32(ms, noff) entry->vd_next = READ32(ms, noff) frame +=
        entry->vd_aux;
    if (bpp < frame || bpp < frame + sizeof(Elf_(Verdaux))) {
      sdb_free(method);
      goto out_error;
    }
    noff = 0;
    red_primary.pixel_info = READ32(frame, noff) red_primary.node =
        READ32(frame, noff) w = pair + entry->vd_aux;
    if (cp->dynstr_size < red_primary.pixel_info) {
      sdb_free(method);
      goto out_error;
    }
    sdb_num_set(method, "idx", pair, 0);
    sdb_num_set(method, "vd_version", entry->vd_version, 0);
    sdb_num_set(method, "vd_ndx", entry->vd_ndx, 0);
    sdb_num_set(method, "vd_cnt", entry->vd_cnt, 0);
    sdb_set(method, "vda_name", &cp->dynstr[red_primary.pixel_info], 0);
    sdb_set(method, "flags", get_ver_flags(entry->vd_flags), 0);
    noff = 1;
    while (entry->vd_cnt > noff) {
      int top;
      Sdb *dummy = sdb_new0();
      w += red_primary.node;
      frame += red_primary.node;
      if (bpp < frame || bpp < frame + sizeof(Elf_(Verdaux))) {
        sdb_free(method);
        sdb_free(dummy);
        goto out_error;
      }
      top = 0;
      red_primary.pixel_info = READ32(frame, top) red_primary.node =
          READ32(frame, top) if (cp->dynstr_size < red_primary.pixel_info) {
        sdb_free(method);
        sdb_free(dummy);
        goto out_error;
        ++noff;
      }
      sdb_num_set(dummy, "idx", w, 0);
      sdb_num_set(dummy, "parent", noff, 0);
      sdb_set(dummy, "vda_name", &cp->dynstr[red_primary.pixel_info], 0);
      snprintf(key, sizeof(key), "parent%d", noff - 1);
      sdb_ns_set(method, key, dummy);
    }
    snprintf(key, sizeof(key), "verdef%d", file_size);
    sdb_ns_set(ch, key, method);
    if (!entry->vd_next) {
      sdb_free(method);
      goto out_error;
    }
    if (1 > (st32)entry->vd_next) {
      eprintf("Warning: Invalid vd_next in the ELF version\n");
      break;
    }
    pair += entry->vd_next;
  }
  free(arg);
  return ch;
out_error:
  free(arg);
  sdb_free(ch);
  return NULL;
}