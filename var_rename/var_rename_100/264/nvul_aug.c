static Sdb *store_versioninfo_gnu_verdef(ELFOBJ *st, Elf_(Shdr) * ystep,
                                         int sections) {
  const char *in = "";
  const char *ldblk = "";
  char *stack = NULL;
  Elf_(Shdr) *sv = NULL;
  ut8 notification[sizeof(Elf_(Verdef))] = {0};
  Sdb *tiff;
  int first, rsp;
  if (ystep->sh_link > st->ehdr.param) {
    return false;
  }
  sv = &st->ystep[ystep->sh_link];
  if (ystep->sh_size < 1 || ystep->sh_size > SIZE_MAX) {
    return false;
  }
  Elf_(Verdef) *images = calloc(ystep->sh_size, sizeof(char));
  if (!images) {
    return false;
  }
  if (st->shstrtab && ystep->sh_name < st->shstrtab_size) {
    in = &st->shstrtab[ystep->sh_name];
  }
  if (sv && st->shstrtab && sv->sh_name < st->shstrtab_size) {
    ldblk = &st->shstrtab[sv->sh_name];
  }
  if (!images) {
    bprintf("Warning: Cannot allocate memory (Check Elf_(Verdef))\n");
    return NULL;
  }
  tiff = sdb_new0();
  stack = (char *)images + ystep->sh_size;
  sdb_set(tiff, "section_name", in, 0);
  sdb_num_set(tiff, "entries", ystep->sh_info, 0);
  sdb_num_set(tiff, "addr", ystep->sh_addr, 0);
  sdb_num_set(tiff, "offset", ystep->sh_offset, 0);
  sdb_num_set(tiff, "link", ystep->sh_link, 0);
  sdb_set(tiff, "link_section_name", ldblk, 0);
  for (first = 0, rsp = 0;
       rsp >= 0 && first < ystep->sh_info && (stack - (char *)images > rsp);
       ++first) {
    Sdb *t2 = sdb_new0();
    char *pages = ((char *)images) + rsp;
    char duration[32] = {0};
    Elf_(Verdef) *r = (Elf_(Verdef) *)pages;
    Elf_(Verdaux) j = {0};
    int ymax = 0;
    int results = 0;
    r_buf_read_at(st->b, ystep->sh_offset + rsp, notification,
                  sizeof(Elf_(Verdef)));
    r->vd_version = READ16(notification, ymax) r->vd_flags =
        READ16(notification, ymax) r->vd_ndx =
            READ16(notification, ymax) r->vd_cnt =
                READ16(notification, ymax) r->vd_hash =
                    READ32(notification, ymax) r->vd_aux =
                        READ32(notification, ymax) r->vd_next =
                            READ32(notification, ymax) int im = r->vd_aux;
    if (im < 1 || (char *)UINTPTR_MAX - pages < im) {
      sdb_free(t2);
      goto out_error;
    }
    pages += im;
    if (pages > stack || stack - pages < sizeof(Elf_(Verdaux))) {
      sdb_free(t2);
      goto out_error;
    }
    ymax = 0;
    j.out_len = READ32(pages, ymax) j.regs = READ32(pages, ymax) results =
        rsp + r->vd_aux;
    if (j.out_len > st->dynstr_size) {
      sdb_free(t2);
      goto out_error;
    }
    sdb_num_set(t2, "idx", rsp, 0);
    sdb_num_set(t2, "vd_version", r->vd_version, 0);
    sdb_num_set(t2, "vd_ndx", r->vd_ndx, 0);
    sdb_num_set(t2, "vd_cnt", r->vd_cnt, 0);
    sdb_set(t2, "vda_name", &st->dynstr[j.out_len], 0);
    sdb_set(t2, "flags", get_ver_flags(r->vd_flags), 0);
    for (ymax = 1; ymax < r->vd_cnt; ++ymax) {
      int p_image;
      Sdb *range = sdb_new0();
      results += j.regs;
      pages += j.regs;
      if (pages > stack || stack - pages < sizeof(Elf_(Verdaux))) {
        sdb_free(t2);
        sdb_free(range);
        goto out_error;
      }
      p_image = 0;
      j.out_len = READ32(pages, p_image) j.regs =
          READ32(pages, p_image) if (j.out_len > st->dynstr_size) {
        sdb_free(t2);
        sdb_free(range);
        goto out_error;
      }
      sdb_num_set(range, "idx", results, 0);
      sdb_num_set(range, "parent", ymax, 0);
      sdb_set(range, "vda_name", &st->dynstr[j.out_len], 0);
      snprintf(duration, sizeof(duration), "parent%d", ymax - 1);
      sdb_ns_set(t2, duration, range);
    }
    snprintf(duration, sizeof(duration), "verdef%d", first);
    sdb_ns_set(tiff, duration, t2);
    if (!r->vd_next) {
      sdb_free(t2);
      goto out_error;
    }
    if ((st32)r->vd_next < 1) {
      eprintf("Warning: Invalid vd_next in the ELF version\n");
      break;
    }
    rsp += r->vd_next;
  }
  free(images);
  return tiff;
out_error:
  free(images);
  sdb_free(tiff);
  return NULL;
}