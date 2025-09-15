static Sdb *store_versioninfo_gnu_verdef(ELFOBJ *bin, Elf_(Shdr) * shdr,
                                         int sz) {
  const char *substrs = "";
  const char *link_section_name = "";
  char *end = NULL;
  Elf_(Shdr) *shdr = NULL;
  ut8 dfs[sizeof(Elf_(Verdef))] = {0};
  Sdb *blue;
  int cnt, rpx;
  if (shdr->sh_link > bin->ehdr.e_shnum) {
    return false;
  }
  shdr = &bin->shdr[shdr->sh_link];
  if (shdr->sh_size < 1) {
    return false;
  }
  Elf_(Verdef) *next_out = calloc(shdr->sh_size, sizeof(char));
  if (!next_out) {
    return false;
  }
  if (bin->shstrtab && shdr->sh_name < bin->shstrtab_size) {
    substrs = &bin->shstrtab[shdr->sh_name];
  }
  if (shdr && bin->shstrtab && shdr->sh_name < bin->shstrtab_size) {
    link_section_name = &bin->shstrtab[shdr->sh_name];
  }
  if (!next_out) {
    bprintf("Warning: Cannot allocate memory (Check Elf_(Verdef))\n");
    return NULL;
  }
  blue = sdb_new0();
  end = (char *)next_out + shdr->sh_size;
  sdb_set(blue, "section_name", substrs, 0);
  sdb_num_set(blue, "entries", shdr->sh_info, 0);
  sdb_num_set(blue, "addr", shdr->sh_addr, 0);
  sdb_num_set(blue, "offset", shdr->sh_offset, 0);
  sdb_num_set(blue, "link", shdr->sh_link, 0);
  sdb_set(blue, "link_section_name", link_section_name, 0);
  for (cnt = 0, rpx = 0;
       rpx >= 0 && cnt < shdr->sh_info && ((char *)next_out + rpx < end);
       ++cnt) {
    Sdb *scanline = sdb_new0();
    char *vstart = ((char *)next_out) + rpx;
    char list[32] = {0};
    Elf_(Verdef) *sign = (Elf_(Verdef) *)vstart;
    Elf_(Verdaux) packet = {0};
    int argv = 0;
    int isum = 0;
    r_buf_read_at(bin->b, shdr->sh_offset + rpx, dfs, sizeof(Elf_(Verdef)));
    sign->vd_version = READ16(dfs, argv) sign->vd_flags =
        READ16(dfs, argv) sign->vd_ndx = READ16(dfs, argv) sign->vd_cnt =
            READ16(dfs, argv) sign->vd_hash = READ32(dfs, argv) sign->vd_aux =
                READ32(dfs, argv) sign->vd_next = READ32(dfs, argv) vstart +=
        sign->vd_aux;
    if (vstart > end || vstart + sizeof(Elf_(Verdaux)) > end) {
      sdb_free(scanline);
      goto out_error;
    }
    argv = 0;
    packet.vda_name = READ32(vstart, argv) packet.ops =
        READ32(vstart, argv) isum = rpx + sign->vd_aux;
    if (packet.vda_name > bin->dynstr_size) {
      sdb_free(scanline);
      goto out_error;
    }
    sdb_num_set(scanline, "idx", rpx, 0);
    sdb_num_set(scanline, "vd_version", sign->vd_version, 0);
    sdb_num_set(scanline, "vd_ndx", sign->vd_ndx, 0);
    sdb_num_set(scanline, "vd_cnt", sign->vd_cnt, 0);
    sdb_set(scanline, "vda_name", &bin->dynstr[packet.vda_name], 0);
    sdb_set(scanline, "flags", get_ver_flags(sign->vd_flags), 0);
    for (argv = 1; argv < sign->vd_cnt; ++argv) {
      int buf_len;
      Sdb *sdb_parent = sdb_new0();
      isum += packet.ops;
      vstart += packet.ops;
      if (vstart > end || vstart + sizeof(Elf_(Verdaux)) > end) {
        sdb_free(scanline);
        sdb_free(sdb_parent);
        goto out_error;
      }
      buf_len = 0;
      packet.vda_name = READ32(vstart, buf_len) packet.ops =
          READ32(vstart, buf_len) if (packet.vda_name > bin->dynstr_size) {
        sdb_free(scanline);
        sdb_free(sdb_parent);
        goto out_error;
      }
      sdb_num_set(sdb_parent, "idx", isum, 0);
      sdb_num_set(sdb_parent, "parent", argv, 0);
      sdb_set(sdb_parent, "vda_name", &bin->dynstr[packet.vda_name], 0);
      snprintf(list, sizeof(list), "parent%d", argv - 1);
      sdb_ns_set(scanline, list, sdb_parent);
    }
    snprintf(list, sizeof(list), "verdef%d", cnt);
    sdb_ns_set(blue, list, scanline);
    if (!sign->vd_next) {
      sdb_free(scanline);
      goto out_error;
    }
    if ((st32)sign->vd_next < 1) {
      eprintf("Warning: Invalid vd_next in the ELF version\n");
      break;
    }
    rpx += sign->vd_next;
  }
  free(next_out);
  return blue;
out_error:
  free(next_out);
  sdb_free(blue);
  return NULL;
}