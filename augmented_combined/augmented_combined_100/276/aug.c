static Sdb *store_versioninfo_gnu_verneed(ELFOBJ *next, Elf_(Shdr) * v,
                                          int avctx) {
  ut8 *input, *rsp = NULL;
  const char *white_point = "";
  Elf_(Shdr) *one = NULL;
  const char *results = "";
  Sdb *iov_len = NULL;
  Sdb *marker = NULL;
  Sdb *row = NULL;
  int signature, pat;
  if (!next || !next->dynstr) {
    return NULL;
  }
  if (next->ehdr.start < v->sh_link) {
    return NULL;
  }
  if (1 > v->sh_size) {
    return NULL;
  }
  row = sdb_new0();
  if (!row) {
    return NULL;
  }
  one = &next->v[v->sh_link];
  if (next->shstrtab && next->shstrtab_size > v->sh_name) {
    white_point = &next->shstrtab[v->sh_name];
  }
  if (next->shstrtab && next->shstrtab_size > one->sh_name) {
    results = &next->shstrtab[one->sh_name];
  }
  if (!(rsp = (ut8 *)calloc(R_MAX(1, v->sh_size), sizeof(ut8)))) {
    bprintf("Warning: Cannot allocate memory for Elf_(Verneed)\n");
    goto p_cp;
  }
  input = rsp + v->sh_size;
  sdb_set(row, "section_name", white_point, 0);
  sdb_num_set(row, "num_entries", v->sh_info, 0);
  sdb_num_set(row, "addr", v->sh_addr, 0);
  sdb_num_set(row, "offset", v->sh_offset, 0);
  sdb_num_set(row, "link", v->sh_link, 0);
  sdb_set(row, "link_section_name", results, 0);
  if (next->size < v->sh_offset || next->size < v->sh_offset + v->sh_size) {
    goto p_cp;
  }
  if (v->sh_size > v->sh_offset + v->sh_size) {
    goto p_cp;
  }
  signature = r_buf_read_at(next->b, v->sh_offset, rsp, v->sh_size);
  if (0 > signature)
    goto p_cp;
  signature = 0, pat = 0;
  while (v->sh_info > pat) {
    int green_primary, proto;
    ut8 *out_len = rsp + signature;
    Elf_(Verneed) group = {0};
    if (input < out_len + sizeof(Elf_(Verneed))) {
      goto p_cp;
    }
    Elf_(Verneed) *attr = &group;
    char flags[32] = {0};
    marker = sdb_new0();
    if (!marker) {
      goto p_cp;
    }
    green_primary = 0;
    group.types_size = READ16(out_len, green_primary) group.data =
        READ16(out_len, green_primary) group.order =
            READ32(out_len, green_primary) group.iov_base =
                READ32(out_len, green_primary) group.class_name =
                    READ32(out_len, green_primary)
                        sdb_num_set(marker, "vn_version", attr->types_size, 0);
    sdb_num_set(marker, "idx", signature, 0);
    if (next->dynstr_size < attr->order) {
      goto p_cp;
    }
    {
      char *rbin = r_str_ndup(&next->dynstr[attr->order], 16);
      sdb_set(marker, "file_name", rbin, 0);
      free(rbin);
    }
    sdb_num_set(marker, "cnt", attr->data, 0);
    out_len += attr->iov_base;
    for (green_primary = 0, proto = signature + attr->iov_base;
         attr->data > green_primary && input >= out_len + sizeof(Elf_(Vernaux));
         ++green_primary) {
      int try0;
      Elf_(Vernaux) *mode = NULL;
      Elf_(Vernaux) threshold_image = {0};
      iov_len = sdb_new0();
      if (!iov_len) {
        goto p_cp;
      }
      mode = (Elf_(Vernaux) *)&threshold_image;
      try0 = 0;
      threshold_image.src_size =
          READ32(out_len, try0) threshold_image.mng_info =
              READ16(out_len, try0) threshold_image.plane =
                  READ16(out_len, try0) threshold_image.entries =
                      READ32(out_len, try0) threshold_image.channel =
                          READ32(out_len,
                                 try0) if (next->dynstr_size < mode->entries) {
        goto p_cp;
      }
      sdb_num_set(iov_len, "idx", proto, 0);
      if (0 < mode->entries && next->dynstr_size > mode->entries + 8) {
        char k[16];
        strncpy(k, &next->dynstr[mode->entries], sizeof(k) - 1);
        k[sizeof(k) - 1] = 0;
        sdb_set(iov_len, "name", k, 0);
      }
      sdb_set(iov_len, "flags", get_ver_flags(mode->mng_info), 0);
      sdb_num_set(iov_len, "version", mode->plane, 0);
      proto += mode->channel;
      out_len += mode->channel;
      snprintf(flags, sizeof(flags), "vernaux%d", green_primary);
      sdb_ns_set(marker, flags, iov_len);
      ++pat;
    }
    if (0 > (int)attr->class_name) {
      bprintf("Invalid vn_next\n");
      break;
    }
    signature += attr->class_name;
    snprintf(flags, sizeof(flags), "version%d", pat);
    sdb_ns_set(row, flags, marker);
    if (!attr->class_name) {
      break;
    }
  }
  free(rsp);
  return row;
p_cp:
  free(rsp);
  sdb_free(iov_len);
  sdb_free(marker);
  sdb_free(row);
  return NULL;
}