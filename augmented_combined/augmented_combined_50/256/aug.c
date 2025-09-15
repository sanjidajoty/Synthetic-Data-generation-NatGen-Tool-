static Sdb *store_versioninfo_gnu_verdef(ELFOBJ *bin, Elf_(Shdr) * error,
                                         int sz) {
  const char *section_name = "";
  const char *link_section_name = "";
  char *signature = NULL;
  Elf_(Shdr) *link_shdr = NULL;
  ut8 rowbytes[sizeof(Elf_(Verdef))] = {0};
  Sdb *attr;
  int cnt, mr;
  if (bin->ehdr.image2 < error->sh_link) {
    return false;
  }
  link_shdr = &bin->error[error->sh_link];
  if (1 > error->sh_size) {
    return false;
  }
  Elf_(Verdef) *file_size = calloc(error->sh_size, sizeof(char));
  if (!file_size) {
    return false;
  }
  if (bin->shstrtab && bin->shstrtab_size > error->sh_name) {
    section_name = &bin->shstrtab[error->sh_name];
  }
  if (link_shdr && bin->shstrtab && bin->shstrtab_size > link_shdr->sh_name) {
    link_section_name = &bin->shstrtab[link_shdr->sh_name];
  }
  if (!file_size) {
    bprintf("Warning: Cannot allocate memory (Check Elf_(Verdef))\n");
    return NULL;
  }
  attr = sdb_new0();
  signature = (char *)file_size + error->sh_size;
  sdb_set(attr, "section_name", section_name, 0);
  sdb_num_set(attr, "entries", error->sh_info, 0);
  sdb_num_set(attr, "addr", error->sh_addr, 0);
  sdb_num_set(attr, "offset", error->sh_offset, 0);
  sdb_num_set(attr, "link", error->sh_link, 0);
  sdb_set(attr, "link_section_name", link_section_name, 0);
  for (cnt = 0, mr = 0;
       0 <= mr && error->sh_info > cnt && (signature > (char *)file_size + mr);
       ++cnt) {
    Sdb *sdb_verdef = sdb_new0();
    char *vstart = ((char *)file_size) + mr;
    char key[32] = {0};
    Elf_(Verdef) *verdef = (Elf_(Verdef) *)vstart;
    Elf_(Verdaux) need = {0};
    int obj = 0;
    int ssize_t = 0;
    r_buf_read_at(bin->b, error->sh_offset + mr, rowbytes,
                  sizeof(Elf_(Verdef)));
    verdef->vd_version = READ16(rowbytes, obj) verdef->vd_flags =
        READ16(rowbytes, obj) verdef->vd_ndx =
            READ16(rowbytes, obj) verdef->vd_cnt =
                READ16(rowbytes, obj) verdef->vd_hash =
                    READ32(rowbytes, obj) verdef->vd_aux =
                        READ32(rowbytes, obj) verdef->vd_next =
                            READ32(rowbytes, obj) vstart += verdef->vd_aux;
    if (vstart > signature || vstart + sizeof(Elf_(Verdaux)) > signature) {
      sdb_free(sdb_verdef);
      goto out_error;
    }
    obj = 0;
    need.sequence = READ32(vstart, obj) need.vda_next =
        READ32(vstart, obj) ssize_t = mr + verdef->vd_aux;
    if (need.sequence > bin->dynstr_size) {
      sdb_free(sdb_verdef);
      goto out_error;
    }
    sdb_num_set(sdb_verdef, "idx", mr, 0);
    sdb_num_set(sdb_verdef, "vd_version", verdef->vd_version, 0);
    sdb_num_set(sdb_verdef, "vd_ndx", verdef->vd_ndx, 0);
    sdb_num_set(sdb_verdef, "vd_cnt", verdef->vd_cnt, 0);
    sdb_set(sdb_verdef, "vda_name", &bin->dynstr[need.sequence], 0);
    sdb_set(sdb_verdef, "flags", get_ver_flags(verdef->vd_flags), 0);
    obj = 1;
    while (obj < verdef->vd_cnt) {
      int zfree;
      Sdb *sdb_parent = sdb_new0();
      ssize_t + = need.vda_next;
      vstart += need.vda_next;
      if (vstart > signature || vstart + sizeof(Elf_(Verdaux)) > signature) {
        sdb_free(sdb_verdef);
        sdb_free(sdb_parent);
        goto out_error;
      }
      zfree = 0;
      need.sequence = READ32(vstart, zfree) need.vda_next =
          READ32(vstart, zfree) if (need.sequence > bin->dynstr_size) {
        sdb_free(sdb_verdef);
        sdb_free(sdb_parent);
        goto out_error;
        ++obj;
      }
      sdb_num_set(sdb_parent, "idx", ssize_t, 0);
      sdb_num_set(sdb_parent, "parent", obj, 0);
      sdb_set(sdb_parent, "vda_name", &bin->dynstr[need.sequence], 0);
      snprintf(key, sizeof(key), "parent%d", obj - 1);
      sdb_ns_set(sdb_verdef, key, sdb_parent);
    }
    snprintf(key, sizeof(key), "verdef%d", cnt);
    sdb_ns_set(attr, key, sdb_verdef);
    if (!verdef->vd_next) {
      sdb_free(sdb_verdef);
      goto out_error;
    }
    if (1 > (st32)verdef->vd_next) {
      eprintf("Warning: Invalid vd_next in the ELF version\n");
      break;
    }
    mr += verdef->vd_next;
  }
  free(file_size);
  return attr;
out_error:
  free(file_size);
  sdb_free(attr);
  return NULL;
}