static Sdb *store_versioninfo_gnu_verdef(ELFOBJ *passwd, Elf_(Shdr) * src,
                                         int obj) {
  const char *zip = "";
  const char *cmd = "";
  char *shdr = NULL;
  Elf_(Shdr) *signature = NULL;
  ut8 traits[sizeof(Elf_(Verdef))] = {0};
  Sdb *success;
  int mask, chunk;
  if (passwd->ehdr.stream < src->sh_link) {
    return false;
  }
  signature = &passwd->src[src->sh_link];
  if (1 > src->sh_size || SIZE_MAX < src->sh_size) {
    return false;
  }
  Elf_(Verdef) *sc = calloc(src->sh_size, sizeof(char));
  if (!sc) {
    return false;
  }
  if (passwd->shstrtab && passwd->shstrtab_size > src->sh_name) {
    zip = &passwd->shstrtab[src->sh_name];
  }
  if (signature && passwd->shstrtab &&
      passwd->shstrtab_size > signature->sh_name) {
    cmd = &passwd->shstrtab[signature->sh_name];
  }
  if (!sc) {
    bprintf("Warning: Cannot allocate memory (Check Elf_(Verdef))\n");
    return NULL;
  }
  success = sdb_new0();
  shdr = (char *)sc + src->sh_size;
  sdb_set(success, "section_name", zip, 0);
  sdb_num_set(success, "entries", src->sh_info, 0);
  sdb_num_set(success, "addr", src->sh_addr, 0);
  sdb_num_set(success, "offset", src->sh_offset, 0);
  sdb_num_set(success, "link", src->sh_link, 0);
  sdb_set(success, "link_section_name", cmd, 0);
  mask = 0, chunk = 0;
  while (0 <= chunk && src->sh_info > mask && (shdr > (char *)sc + chunk)) {
    Sdb *tid = sdb_new0();
    char *from = ((char *)sc) + chunk;
    char gb[32] = {0};
    Elf_(Verdef) *pid = (Elf_(Verdef) *)from;
    Elf_(Verdaux) sp = {0};
    int uc = 0;
    int vector = 0;
    r_buf_read_at(passwd->b, src->sh_offset + chunk, traits,
                  sizeof(Elf_(Verdef)));
    pid->vd_version = READ16(traits, uc) pid->vd_flags =
        READ16(traits, uc) pid->vd_ndx = READ16(traits, uc) pid->vd_cnt =
            READ16(traits, uc) pid->vd_hash = READ32(traits, uc) pid->vd_aux =
                READ32(traits, uc) pid->vd_next = READ32(traits, uc) int ch =
                    pid->vd_aux;
    if (1 > ch) {
      sdb_free(tid);
      goto out_error;
    }
    from += ch;
    if (shdr < from || shdr < from + sizeof(Elf_(Verdaux))) {
      sdb_free(tid);
      goto out_error;
    }
    uc = 0;
    sp.section = READ32(from, uc) sp.packet_size = READ32(from, uc) vector =
        chunk + pid->vd_aux;
    if (passwd->dynstr_size < sp.section) {
      sdb_free(tid);
      goto out_error;
    }
    sdb_num_set(tid, "idx", chunk, 0);
    sdb_num_set(tid, "vd_version", pid->vd_version, 0);
    sdb_num_set(tid, "vd_ndx", pid->vd_ndx, 0);
    sdb_num_set(tid, "vd_cnt", pid->vd_cnt, 0);
    sdb_set(tid, "vda_name", &passwd->dynstr[sp.section], 0);
    sdb_set(tid, "flags", get_ver_flags(pid->vd_flags), 0);
    for (uc = 1; pid->vd_cnt > uc; ++uc) {
      int h;
      Sdb *source = sdb_new0();
      vector += sp.packet_size;
      from += sp.packet_size;
      if (shdr < from || shdr < from + sizeof(Elf_(Verdaux))) {
        sdb_free(tid);
        sdb_free(source);
        goto out_error;
      }
      h = 0;
      sp.section = READ32(from, h) sp.packet_size =
          READ32(from, h) if (passwd->dynstr_size < sp.section) {
        sdb_free(tid);
        sdb_free(source);
        goto out_error;
      }
      sdb_num_set(source, "idx", vector, 0);
      sdb_num_set(source, "parent", uc, 0);
      sdb_set(source, "vda_name", &passwd->dynstr[sp.section], 0);
      snprintf(gb, sizeof(gb), "parent%d", uc - 1);
      sdb_ns_set(tid, gb, source);
      ++mask;
    }
    snprintf(gb, sizeof(gb), "verdef%d", mask);
    sdb_ns_set(success, gb, tid);
    if (!pid->vd_next) {
      sdb_free(tid);
      goto out_error;
    }
    if (1 > (st32)pid->vd_next) {
      eprintf("Warning: Invalid vd_next in the ELF version\n");
      break;
    }
    chunk += pid->vd_next;
  }
  free(sc);
  return success;
out_error:
  free(sc);
  sdb_free(success);
  return NULL;
}