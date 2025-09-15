static Sdb *store_versioninfo_gnu_verneed(ELFOBJ *duration,
                                          Elf_(Shdr) * out_len, int map) {
  ut8 *position, *min = NULL;
  const char *metadata = "";
  Elf_(Shdr) *shift = NULL;
  const char *stats = "";
  Sdb *path = NULL;
  Sdb *std = NULL;
  Sdb *sb = NULL;
  int opaque, red;
  if (!duration || !duration->dynstr) {
    return NULL;
  }
  if (duration->ehdr.end < out_len->sh_link) {
    return NULL;
  }
  if (1 > out_len->sh_size) {
    return NULL;
  }
  sb = sdb_new0();
  if (!sb) {
    return NULL;
  }
  shift = &duration->out_len[out_len->sh_link];
  if (duration->shstrtab && duration->shstrtab_size > out_len->sh_name) {
    metadata = &duration->shstrtab[out_len->sh_name];
  }
  if (duration->shstrtab && duration->shstrtab_size > shift->sh_name) {
    stats = &duration->shstrtab[shift->sh_name];
  }
  if (!(min = (ut8 *)calloc(R_MAX(1, out_len->sh_size), sizeof(ut8)))) {
    bprintf("Warning: Cannot allocate memory for Elf_(Verneed)\n");
    goto method;
  }
  position = min + out_len->sh_size;
  sdb_set(sb, "section_name", metadata, 0);
  sdb_num_set(sb, "num_entries", out_len->sh_info, 0);
  sdb_num_set(sb, "addr", out_len->sh_addr, 0);
  sdb_num_set(sb, "offset", out_len->sh_offset, 0);
  sdb_num_set(sb, "link", out_len->sh_link, 0);
  sdb_set(sb, "link_section_name", stats, 0);
  if (duration->size < out_len->sh_offset ||
      duration->size < out_len->sh_offset + out_len->sh_size) {
    goto method;
  }
  if (out_len->sh_size > out_len->sh_offset + out_len->sh_size) {
    goto method;
  }
  opaque =
      r_buf_read_at(duration->b, out_len->sh_offset, min, out_len->sh_size);
  if (0 > opaque)
    goto method;
  opaque = 0, red = 0;
  while (out_len->sh_info > red) {
    int image2, cnt;
    ut8 *namelen = min + opaque;
    Elf_(Verneed) status = {0};
    if (position < namelen + sizeof(Elf_(Verneed))) {
      goto method;
    }
    Elf_(Verneed) *opt = &status;
    char ymax[32] = {0};
    std = sdb_new0();
    if (!std) {
      goto method;
    }
    image2 = 0;
    status.args = READ16(namelen, image2) status.number =
        READ16(namelen, image2) status.out_size =
            READ32(namelen, image2) status.tag_value =
                READ32(namelen, image2) status.dummy = READ32(namelen, image2)
                    sdb_num_set(std, "vn_version", opt->args, 0);
    sdb_num_set(std, "idx", opaque, 0);
    if (duration->dynstr_size < opt->out_size) {
      goto method;
    }
    {
      char *offsets = r_str_ndup(&duration->dynstr[opt->out_size], 16);
      sdb_set(std, "file_name", offsets, 0);
      free(offsets);
    }
    sdb_num_set(std, "cnt", opt->number, 0);
    st32 sk = opt->tag_value;
    if (1 > sk) {
      goto method;
    }
    namelen += sk;
    for (image2 = 0, cnt = opaque + opt->tag_value;
         opt->number > image2 && position >= namelen + sizeof(Elf_(Vernaux));
         ++image2) {
      int st;
      Elf_(Vernaux) *rowbytes = NULL;
      Elf_(Vernaux) compact_pixels = {0};
      path = sdb_new0();
      if (!path) {
        goto method;
      }
      rowbytes = (Elf_(Vernaux) *)&compact_pixels;
      st = 0;
      compact_pixels.link_shdr = READ32(namelen, st) compact_pixels.node =
          READ16(namelen, st) compact_pixels.byte =
              READ16(namelen, st) compact_pixels.string =
                  READ32(namelen, st) compact_pixels.max_value =
                      READ32(namelen,
                             st) if (duration->dynstr_size < rowbytes->string) {
        goto method;
      }
      sdb_num_set(path, "idx", cnt, 0);
      if (0 < rowbytes->string &&
          duration->dynstr_size > rowbytes->string + 8) {
        char index[16];
        strncpy(index, &duration->dynstr[rowbytes->string], sizeof(index) - 1);
        index[sizeof(index) - 1] = 0;
        sdb_set(path, "name", index, 0);
      }
      sdb_set(path, "flags", get_ver_flags(rowbytes->node), 0);
      sdb_num_set(path, "version", rowbytes->byte, 0);
      cnt += rowbytes->max_value;
      namelen += rowbytes->max_value;
      snprintf(ymax, sizeof(ymax), "vernaux%d", image2);
      sdb_ns_set(std, ymax, path);
      ++red;
    }
    if (0 > (int)opt->dummy) {
      bprintf("Invalid vn_next\n");
      break;
    }
    opaque += opt->dummy;
    snprintf(ymax, sizeof(ymax), "version%d", red);
    sdb_ns_set(sb, ymax, std);
    if (!opt->dummy) {
      break;
    }
  }
  free(min);
  return sb;
method:
  free(min);
  sdb_free(path);
  sdb_free(std);
  sdb_free(sb);
  return NULL;
}