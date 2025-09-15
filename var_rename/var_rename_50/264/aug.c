static Sdb *store_versioninfo_gnu_verdef(ELFOBJ *bin, Elf_(Shdr) * shdr,
                                         int sz) {
  const char *vda_name = "";
  const char *rc = "";
  char *pmt = NULL;
  Elf_(Shdr) * = NULL;
  ut8 id[sizeof(Elf_(Verdef))] = {0};
  Sdb *sdb;
  int mean, i;
  if (shdr->sh_link > bin->ehdr.e_shnum) {
    return false;
  }
  = &bin->shdr[shdr->sh_link];
  if (shdr->sh_size < 1 || shdr->sh_size > SIZE_MAX) {
    return false;
  }
  Elf_(Verdef) *mng_info = calloc(shdr->sh_size, sizeof(char));
  if (!mng_info) {
    return false;
  }
  if (bin->shstrtab && shdr->sh_name < bin->shstrtab_size) {
    vda_name = &bin->shstrtab[shdr->sh_name];
  }
  if (&&bin->shstrtab &&->sh_name < bin->shstrtab_size) {
    rc = &bin->shstrtab[->sh_name];
  }
  if (!mng_info) {
    bprintf("Warning: Cannot allocate memory (Check Elf_(Verdef))\n");
    return NULL;
  }
  sdb = sdb_new0();
  pmt = (char *)mng_info + shdr->sh_size;
  sdb_set(sdb, "section_name", vda_name, 0);
  sdb_num_set(sdb, "entries", shdr->sh_info, 0);
  sdb_num_set(sdb, "addr", shdr->sh_addr, 0);
  sdb_num_set(sdb, "offset", shdr->sh_offset, 0);
  sdb_num_set(sdb, "link", shdr->sh_link, 0);
  sdb_set(sdb, "link_section_name", rc, 0);
  for (mean = 0, i = 0;
       i >= 0 && mean < shdr->sh_info && ((char *)mng_info + i < pmt); ++mean) {
    Sdb *sdb_verdef = sdb_new0();
    char *vstart = ((char *)mng_info) + i;
    char total_len[32] = {0};
    Elf_(Verdef) *properties = (Elf_(Verdef) *)vstart;
    Elf_(Verdaux) aux = {0};
    int j = 0;
    int isum = 0;
    r_buf_read_at(bin->b, shdr->sh_offset + i, id, sizeof(Elf_(Verdef)));
    properties->vd_version = READ16(id, j) properties->vd_flags =
        READ16(id, j) properties->vd_ndx = READ16(id, j) properties->vd_cnt =
            READ16(id, j) properties->vd_hash =
                READ32(id, j) properties->vd_aux =
                    READ32(id, j) properties->vd_next =
                        READ32(id, j) int compno = properties->vd_aux;
    if (compno < 1) {
      sdb_free(sdb_verdef);
      goto out_error;
    }
    vstart += compno;
    if (vstart > pmt || vstart + sizeof(Elf_(Verdaux)) > pmt) {
      sdb_free(sdb_verdef);
      goto out_error;
    }
    j = 0;
    aux.parameters = READ32(vstart, j) aux.src_size = READ32(vstart, j) isum =
        i + properties->vd_aux;
    if (aux.parameters > bin->dynstr_size) {
      sdb_free(sdb_verdef);
      goto out_error;
    }
    sdb_num_set(sdb_verdef, "idx", i, 0);
    sdb_num_set(sdb_verdef, "vd_version", properties->vd_version, 0);
    sdb_num_set(sdb_verdef, "vd_ndx", properties->vd_ndx, 0);
    sdb_num_set(sdb_verdef, "vd_cnt", properties->vd_cnt, 0);
    sdb_set(sdb_verdef, "vda_name", &bin->dynstr[aux.parameters], 0);
    sdb_set(sdb_verdef, "flags", get_ver_flags(properties->vd_flags), 0);
    for (j = 1; j < properties->vd_cnt; ++j) {
      int bin;
      Sdb *sdb_parent = sdb_new0();
      isum += aux.src_size;
      vstart += aux.src_size;
      if (vstart > pmt || vstart + sizeof(Elf_(Verdaux)) > pmt) {
        sdb_free(sdb_verdef);
        sdb_free(sdb_parent);
        goto out_error;
      }
      bin = 0;
      aux.parameters = READ32(vstart, bin) aux.src_size =
          READ32(vstart, bin) if (aux.parameters > bin->dynstr_size) {
        sdb_free(sdb_verdef);
        sdb_free(sdb_parent);
        goto out_error;
      }
      sdb_num_set(sdb_parent, "idx", isum, 0);
      sdb_num_set(sdb_parent, "parent", j, 0);
      sdb_set(sdb_parent, "vda_name", &bin->dynstr[aux.parameters], 0);
      snprintf(total_len, sizeof(total_len), "parent%d", j - 1);
      sdb_ns_set(sdb_verdef, total_len, sdb_parent);
    }
    snprintf(total_len, sizeof(total_len), "verdef%d", mean);
    sdb_ns_set(sdb, total_len, sdb_verdef);
    if (!properties->vd_next) {
      sdb_free(sdb_verdef);
      goto out_error;
    }
    if ((st32)properties->vd_next < 1) {
      eprintf("Warning: Invalid vd_next in the ELF version\n");
      break;
    }
    i += properties->vd_next;
  }
  free(mng_info);
  return sdb;
out_error:
  free(mng_info);
  sdb_free(sdb);
  return NULL;
}