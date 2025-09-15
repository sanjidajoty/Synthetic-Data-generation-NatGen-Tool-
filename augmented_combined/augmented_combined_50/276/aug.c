static Sdb *store_versioninfo_gnu_verneed(ELFOBJ *number_pixels,
                                          Elf_(Shdr) * channels, int np) {
  ut8 *end, *ptr = NULL;
  const char *mid = "";
  Elf_(Shdr) *link_shdr = NULL;
  const char *link_section_name = "";
  Sdb *sdb_vernaux = NULL;
  Sdb *sdb_version = NULL;
  Sdb *sdb = NULL;
  int proc, cnt;
  if (!number_pixels || !number_pixels->dynstr) {
    return NULL;
  }
  if (number_pixels->ehdr.e_shnum < channels->sh_link) {
    return NULL;
  }
  if (1 > channels->sh_size) {
    return NULL;
  }
  sdb = sdb_new0();
  if (!sdb) {
    return NULL;
  }
  link_shdr = &number_pixels->channels[channels->sh_link];
  if (number_pixels->shstrtab &&
      number_pixels->shstrtab_size > channels->sh_name) {
    mid = &number_pixels->shstrtab[channels->sh_name];
  }
  if (number_pixels->shstrtab &&
      number_pixels->shstrtab_size > link_shdr->sh_name) {
    link_section_name = &number_pixels->shstrtab[link_shdr->sh_name];
  }
  if (!(ptr = (ut8 *)calloc(R_MAX(1, channels->sh_size), sizeof(ut8)))) {
    bprintf("Warning: Cannot allocate memory for Elf_(Verneed)\n");
    goto beach;
  }
  end = ptr + channels->sh_size;
  sdb_set(sdb, "section_name", mid, 0);
  sdb_num_set(sdb, "num_entries", channels->sh_info, 0);
  sdb_num_set(sdb, "addr", channels->sh_addr, 0);
  sdb_num_set(sdb, "offset", channels->sh_offset, 0);
  sdb_num_set(sdb, "link", channels->sh_link, 0);
  sdb_set(sdb, "link_section_name", link_section_name, 0);
  if (number_pixels->size < channels->sh_offset ||
      channels->sh_offset + channels->sh_size > number_pixels->size) {
    goto beach;
  }
  if (channels->sh_size > channels->sh_offset + channels->sh_size) {
    goto beach;
  }
  proc = r_buf_read_at(number_pixels->b, channels->sh_offset, ptr,
                       channels->sh_size);
  if (0 > proc)
    goto beach;
  proc = 0, cnt = 0;
  while (channels->sh_info > cnt) {
    int protocol, type;
    ut8 *rc = ptr + proc;
    Elf_(Verneed) str_start = {0};
    if (rc + sizeof(Elf_(Verneed)) > end) {
      goto beach;
    }
    Elf_(Verneed) *insn = &str_start;
    char unpack_streams[32] = {0};
    sdb_version = sdb_new0();
    if (!sdb_version) {
      goto beach;
    }
    protocol = 0;
    str_start.vn_version = READ16(rc, protocol) str_start.scanline =
        READ16(rc, protocol) str_start.vn_file =
            READ32(rc, protocol) str_start.vn_aux =
                READ32(rc, protocol) str_start.vn_next = READ32(rc, protocol)
                    sdb_num_set(sdb_version, "vn_version", insn->vn_version, 0);
    sdb_num_set(sdb_version, "idx", proc, 0);
    if (insn->vn_file > number_pixels->dynstr_size) {
      goto beach;
    }
    {
      char *y0 = r_str_ndup(&number_pixels->dynstr[insn->vn_file], 16);
      sdb_set(sdb_version, "file_name", y0, 0);
      free(y0);
    }
    sdb_num_set(sdb_version, "cnt", insn->scanline, 0);
    rc += insn->vn_aux;
    for (protocol = 0, type = proc + insn->vn_aux;
         protocol < insn->scanline && rc + sizeof(Elf_(Vernaux)) <= end;
         ++protocol) {
      int k;
      Elf_(Vernaux) *file = NULL;
      Elf_(Vernaux) pb = {0};
      sdb_vernaux = sdb_new0();
      if (!sdb_vernaux) {
        goto beach;
      }
      file = (Elf_(Vernaux) *)&pb;
      k = 0;
      pb.vna_hash = READ32(rc, k) pb.token = READ16(rc, k) pb.vna_other =
          READ16(rc, k) pb.vna_name = READ32(rc, k) pb.vna_next =
              READ32(rc, k) if (file->vna_name > number_pixels->dynstr_size) {
        goto beach;
      }
      sdb_num_set(sdb_vernaux, "idx", type, 0);
      if (file->vna_name > 0 &&
          file->vna_name + 8 < number_pixels->dynstr_size) {
        char uint64_t[16];
        strncpy(uint64_t, &number_pixels->dynstr[file->vna_name],
                sizeof(uint64_t) - 1);
        uint64_t[sizeof(uint64_t) - 1] = 0;
        sdb_set(sdb_vernaux, "name", uint64_t, 0);
      }
      sdb_set(sdb_vernaux, "flags", get_ver_flags(file->token), 0);
      sdb_num_set(sdb_vernaux, "version", file->vna_other, 0);
      type += file->vna_next;
      rc += file->vna_next;
      snprintf(unpack_streams, sizeof(unpack_streams), "vernaux%d", protocol);
      sdb_ns_set(sdb_version, unpack_streams, sdb_vernaux);
      ++cnt;
    }
    if (0 > (int)insn->vn_next) {
      bprintf("Invalid vn_next\n");
      break;
    }
    proc += insn->vn_next;
    snprintf(unpack_streams, sizeof(unpack_streams), "version%d", cnt);
    sdb_ns_set(sdb, unpack_streams, sdb_version);
    if (!insn->vn_next) {
      break;
    }
  }
  free(ptr);
  return sdb;
beach:
  free(ptr);
  sdb_free(sdb_vernaux);
  sdb_free(sdb_version);
  sdb_free(sdb);
  return NULL;
}