static Sdb *store_versioninfo_gnu_verdef(ELFOBJ *magick, Elf_(Shdr) * pool,
                                         int sz) {
  const char *section_name = "";
  const char *avail_in = "";
  char *read_info = NULL;
  Elf_(Shdr) *ymax = NULL;
  ut8 scene[sizeof(Elf_(Verdef))] = {0};
  Sdb *rqst;
  int tag, i;
  if (pool->sh_link > magick->ehdr.e_shnum) {
    return false;
  }
  ymax = &magick->pool[pool->sh_link];
  if (pool->sh_size < 1) {
    return false;
  }
  Elf_(Verdef) *defs = calloc(pool->sh_size, sizeof(char));
  if (!defs) {
    return false;
  }
  if (magick->shstrtab && pool->sh_name < magick->shstrtab_size) {
    section_name = &magick->shstrtab[pool->sh_name];
  }
  if (ymax && magick->shstrtab && ymax->sh_name < magick->shstrtab_size) {
    avail_in = &magick->shstrtab[ymax->sh_name];
  }
  if (!defs) {
    bprintf("Warning: Cannot allocate memory (Check Elf_(Verdef))\n");
    return NULL;
  }
  rqst = sdb_new0();
  read_info = (char *)defs + pool->sh_size;
  sdb_set(rqst, "section_name", section_name, 0);
  sdb_num_set(rqst, "entries", pool->sh_info, 0);
  sdb_num_set(rqst, "addr", pool->sh_addr, 0);
  sdb_num_set(rqst, "offset", pool->sh_offset, 0);
  sdb_num_set(rqst, "link", pool->sh_link, 0);
  sdb_set(rqst, "link_section_name", avail_in, 0);
  for (tag = 0, i = 0;
       i >= 0 && tag < pool->sh_info && ((char *)defs + i < read_info); ++tag) {
    Sdb *sv = sdb_new0();
    char *class_name = ((char *)defs) + i;
    char key[32] = {0};
    Elf_(Verdef) *__user = (Elf_(Verdef) *)class_name;
    Elf_(Verdaux) aux = {0};
    int msg = 0;
    int isum = 0;
    r_buf_read_at(magick->b, pool->sh_offset + i, scene, sizeof(Elf_(Verdef)));
    __user->vd_version = READ16(scene, msg) __user->vd_flags =
        READ16(scene, msg) __user->vd_ndx = READ16(scene, msg) __user->vd_cnt =
            READ16(scene, msg) __user->vd_hash =
                READ32(scene, msg) __user->vd_aux =
                    READ32(scene, msg) __user->vd_next =
                        READ32(scene, msg) int vdaux = __user->vd_aux;
    if (vdaux < 1) {
      sdb_free(sv);
      goto out_error;
    }
    class_name += vdaux;
    if (class_name > read_info ||
        class_name + sizeof(Elf_(Verdaux)) > read_info) {
      sdb_free(sv);
      goto out_error;
    }
    msg = 0;
    aux.vda_name = READ32(class_name, msg) aux.vda_next =
        READ32(class_name, msg) isum = i + __user->vd_aux;
    if (aux.vda_name > magick->dynstr_size) {
      sdb_free(sv);
      goto out_error;
    }
    sdb_num_set(sv, "idx", i, 0);
    sdb_num_set(sv, "vd_version", __user->vd_version, 0);
    sdb_num_set(sv, "vd_ndx", __user->vd_ndx, 0);
    sdb_num_set(sv, "vd_cnt", __user->vd_cnt, 0);
    sdb_set(sv, "vda_name", &magick->dynstr[aux.vda_name], 0);
    sdb_set(sv, "flags", get_ver_flags(__user->vd_flags), 0);
    for (msg = 1; msg < __user->vd_cnt; ++msg) {
      int str;
      Sdb *sdb_parent = sdb_new0();
      isum += aux.vda_next;
      class_name += aux.vda_next;
      if (class_name > read_info ||
          class_name + sizeof(Elf_(Verdaux)) > read_info) {
        sdb_free(sv);
        sdb_free(sdb_parent);
        goto out_error;
      }
      str = 0;
      aux.vda_name = READ32(class_name, str) aux.vda_next =
          READ32(class_name, str) if (aux.vda_name > magick->dynstr_size) {
        sdb_free(sv);
        sdb_free(sdb_parent);
        goto out_error;
      }
      sdb_num_set(sdb_parent, "idx", isum, 0);
      sdb_num_set(sdb_parent, "parent", msg, 0);
      sdb_set(sdb_parent, "vda_name", &magick->dynstr[aux.vda_name], 0);
      snprintf(key, sizeof(key), "parent%d", msg - 1);
      sdb_ns_set(sv, key, sdb_parent);
    }
    snprintf(key, sizeof(key), "verdef%d", tag);
    sdb_ns_set(rqst, key, sv);
    if (!__user->vd_next) {
      sdb_free(sv);
      goto out_error;
    }
    if ((st32)__user->vd_next < 1) {
      eprintf("Warning: Invalid vd_next in the ELF version\n");
      break;
    }
    i += __user->vd_next;
  }
  free(defs);
  return rqst;
out_error:
  free(defs);
  sdb_free(rqst);
  return NULL;
}