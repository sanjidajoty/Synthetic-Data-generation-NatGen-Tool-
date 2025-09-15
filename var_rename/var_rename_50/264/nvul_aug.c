static Sdb *store_versioninfo_gnu_verdef(ELFOBJ *ops, Elf_(Shdr) * subtype,
                                         int sz) {
  const char *top = "";
  const char *link_section_name = "";
  char *end = NULL;
  Elf_(Shdr) *link_shdr = NULL;
  ut8 sym_count[sizeof(Elf_(Verdef))] = {0};
  Sdb *timestamp;
  int cnt, retval;
  if (subtype->sh_link > ops->ehdr.e_shnum) {
    return false;
  }
  link_shdr = &ops->subtype[subtype->sh_link];
  if (subtype->sh_size < 1 || subtype->sh_size > SIZE_MAX) {
    return false;
  }
  Elf_(Verdef) *scene = calloc(subtype->sh_size, sizeof(char));
  if (!scene) {
    return false;
  }
  if (ops->shstrtab && subtype->sh_name < ops->shstrtab_size) {
    top = &ops->shstrtab[subtype->sh_name];
  }
  if (link_shdr && ops->shstrtab && link_shdr->sh_name < ops->shstrtab_size) {
    link_section_name = &ops->shstrtab[link_shdr->sh_name];
  }
  if (!scene) {
    bprintf("Warning: Cannot allocate memory (Check Elf_(Verdef))\n");
    return NULL;
  }
  timestamp = sdb_new0();
  end = (char *)scene + subtype->sh_size;
  sdb_set(timestamp, "section_name", top, 0);
  sdb_num_set(timestamp, "entries", subtype->sh_info, 0);
  sdb_num_set(timestamp, "addr", subtype->sh_addr, 0);
  sdb_num_set(timestamp, "offset", subtype->sh_offset, 0);
  sdb_num_set(timestamp, "link", subtype->sh_link, 0);
  sdb_set(timestamp, "link_section_name", link_section_name, 0);
  for (cnt = 0, retval = 0;
       retval >= 0 && cnt < subtype->sh_info && (end - (char *)scene > retval);
       ++cnt) {
    Sdb *id = sdb_new0();
    char *args = ((char *)scene) + retval;
    char l_tcp[32] = {0};
    Elf_(Verdef) *idx = (Elf_(Verdef) *)args;
    Elf_(Verdaux) aux = {0};
    int clone_info = 0;
    int isum = 0;
    r_buf_read_at(ops->b, subtype->sh_offset + retval, sym_count,
                  sizeof(Elf_(Verdef)));
    idx->vd_version = READ16(sym_count, clone_info) idx->vd_flags =
        READ16(sym_count, clone_info)
            idx->vd_ndx = READ16(sym_count, clone_info) idx->vd_cnt =
            READ16(sym_count, clone_info) idx->vd_hash =
                READ32(sym_count, clone_info) idx->vd_aux =
                    READ32(sym_count, clone_info) idx->vd_next =
                        READ32(sym_count, clone_info) int p_cp = idx->vd_aux;
    if (p_cp < 1 || (char *)UINTPTR_MAX - args < p_cp) {
      sdb_free(id);
      goto out_error;
    }
    args += p_cp;
    if (args > end || end - args < sizeof(Elf_(Verdaux))) {
      sdb_free(id);
      goto out_error;
    }
    clone_info = 0;
    aux.vda_name = READ32(args, clone_info) aux.vda_next =
        READ32(args, clone_info) isum = retval + idx->vd_aux;
    if (aux.vda_name > ops->dynstr_size) {
      sdb_free(id);
      goto out_error;
    }
    sdb_num_set(id, "idx", retval, 0);
    sdb_num_set(id, "vd_version", idx->vd_version, 0);
    sdb_num_set(id, "vd_ndx", idx->vd_ndx, 0);
    sdb_num_set(id, "vd_cnt", idx->vd_cnt, 0);
    sdb_set(id, "vda_name", &ops->dynstr[aux.vda_name], 0);
    sdb_set(id, "flags", get_ver_flags(idx->vd_flags), 0);
    for (clone_info = 1; clone_info < idx->vd_cnt; ++clone_info) {
      int k;
      Sdb *sdb_parent = sdb_new0();
      isum += aux.vda_next;
      args += aux.vda_next;
      if (args > end || end - args < sizeof(Elf_(Verdaux))) {
        sdb_free(id);
        sdb_free(sdb_parent);
        goto out_error;
      }
      k = 0;
      aux.vda_name = READ32(args, k) aux.vda_next =
          READ32(args, k) if (aux.vda_name > ops->dynstr_size) {
        sdb_free(id);
        sdb_free(sdb_parent);
        goto out_error;
      }
      sdb_num_set(sdb_parent, "idx", isum, 0);
      sdb_num_set(sdb_parent, "parent", clone_info, 0);
      sdb_set(sdb_parent, "vda_name", &ops->dynstr[aux.vda_name], 0);
      snprintf(l_tcp, sizeof(l_tcp), "parent%d", clone_info - 1);
      sdb_ns_set(id, l_tcp, sdb_parent);
    }
    snprintf(l_tcp, sizeof(l_tcp), "verdef%d", cnt);
    sdb_ns_set(timestamp, l_tcp, id);
    if (!idx->vd_next) {
      sdb_free(id);
      goto out_error;
    }
    if ((st32)idx->vd_next < 1) {
      eprintf("Warning: Invalid vd_next in the ELF version\n");
      break;
    }
    retval += idx->vd_next;
  }
  free(scene);
  return timestamp;
out_error:
  free(scene);
  sdb_free(timestamp);
  return NULL;
}