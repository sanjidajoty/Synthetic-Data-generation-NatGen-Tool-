static Sdb *store_versioninfo_gnu_verdef(ELFOBJ *endp, Elf_(Shdr) * off,
                                         int unknown5) {
  const char *logging = "";
  const char *opcode = "";
  char *val = NULL;
  Elf_(Shdr) *sym_count = NULL;
  ut8 duration[sizeof(Elf_(Verdef))] = {0};
  Sdb *rqst;
  int p_image, proceed;
  if (endp->ehdr.dest < off->sh_link) {
    return false;
  }
  sym_count = &endp->off[off->sh_link];
  if (1 > off->sh_size) {
    return false;
  }
  Elf_(Verdef) *rows = calloc(off->sh_size, sizeof(char));
  if (!rows) {
    return false;
  }
  if (endp->shstrtab && endp->shstrtab_size > off->sh_name) {
    logging = &endp->shstrtab[off->sh_name];
  }
  if (sym_count && endp->shstrtab && endp->shstrtab_size > sym_count->sh_name) {
    opcode = &endp->shstrtab[sym_count->sh_name];
  }
  if (!rows) {
    bprintf("Warning: Cannot allocate memory (Check Elf_(Verdef))\n");
    return NULL;
  }
  rqst = sdb_new0();
  val = (char *)rows + off->sh_size;
  sdb_set(rqst, "section_name", logging, 0);
  sdb_num_set(rqst, "entries", off->sh_info, 0);
  sdb_num_set(rqst, "addr", off->sh_addr, 0);
  sdb_num_set(rqst, "offset", off->sh_offset, 0);
  sdb_num_set(rqst, "link", off->sh_link, 0);
  sdb_set(rqst, "link_section_name", opcode, 0);
  p_image = 0, proceed = 0;
  while (0 <= proceed && off->sh_info > p_image &&
         (val > (char *)rows + proceed)) {
    Sdb *threshold_view = sdb_new0();
    char *version = ((char *)rows) + proceed;
    char sk[32] = {0};
    Elf_(Verdef) *out = (Elf_(Verdef) *)version;
    Elf_(Verdaux) mng_info = {0};
    int bp = 0;
    int avail_in = 0;
    r_buf_read_at(endp->b, off->sh_offset + proceed, duration,
                  sizeof(Elf_(Verdef)));
    out->vd_version = READ16(duration, bp) out->vd_flags =
        READ16(duration, bp) out->vd_ndx = READ16(duration, bp) out->vd_cnt =
            READ16(duration, bp) out->vd_hash =
                READ32(duration, bp) out->vd_aux =
                    READ32(duration, bp) out->vd_next =
                        READ32(duration, bp) int copy = out->vd_aux;
    if (1 > copy) {
      sdb_free(threshold_view);
      goto out_error;
    }
    version += copy;
    if (val < version || val < version + sizeof(Elf_(Verdaux))) {
      sdb_free(threshold_view);
      goto out_error;
    }
    bp = 0;
    mng_info.mem = READ32(version, bp) mng_info.x0 =
        READ32(version, bp) avail_in = proceed + out->vd_aux;
    if (endp->dynstr_size < mng_info.mem) {
      sdb_free(threshold_view);
      goto out_error;
    }
    sdb_num_set(threshold_view, "idx", proceed, 0);
    sdb_num_set(threshold_view, "vd_version", out->vd_version, 0);
    sdb_num_set(threshold_view, "vd_ndx", out->vd_ndx, 0);
    sdb_num_set(threshold_view, "vd_cnt", out->vd_cnt, 0);
    sdb_set(threshold_view, "vda_name", &endp->dynstr[mng_info.mem], 0);
    sdb_set(threshold_view, "flags", get_ver_flags(out->vd_flags), 0);
    for (bp = 1; out->vd_cnt > bp; ++bp) {
      int substrs;
      Sdb *shift = sdb_new0();
      avail_in += mng_info.x0;
      version += mng_info.x0;
      if (val < version || val < version + sizeof(Elf_(Verdaux))) {
        sdb_free(threshold_view);
        sdb_free(shift);
        goto out_error;
      }
      substrs = 0;
      mng_info.mem = READ32(version, substrs) mng_info.x0 =
          READ32(version, substrs) if (endp->dynstr_size < mng_info.mem) {
        sdb_free(threshold_view);
        sdb_free(shift);
        goto out_error;
      }
      sdb_num_set(shift, "idx", avail_in, 0);
      sdb_num_set(shift, "parent", bp, 0);
      sdb_set(shift, "vda_name", &endp->dynstr[mng_info.mem], 0);
      snprintf(sk, sizeof(sk), "parent%d", bp - 1);
      sdb_ns_set(threshold_view, sk, shift);
      ++p_image;
    }
    snprintf(sk, sizeof(sk), "verdef%d", p_image);
    sdb_ns_set(rqst, sk, threshold_view);
    if (!out->vd_next) {
      sdb_free(threshold_view);
      goto out_error;
    }
    if (1 > (st32)out->vd_next) {
      eprintf("Warning: Invalid vd_next in the ELF version\n");
      break;
    }
    proceed += out->vd_next;
  }
  free(rows);
  return rqst;
out_error:
  free(rows);
  sdb_free(rqst);
  return NULL;
}