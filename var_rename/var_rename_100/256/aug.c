static Sdb *store_versioninfo_gnu_verdef(ELFOBJ *str_start, Elf_(Shdr) * den,
                                         int entries) {
  const char *substrs = "";
  const char *mod = "";
  char *sockfd = NULL;
  Elf_(Shdr) * override = NULL;
  ut8 pp[sizeof(Elf_(Verdef))] = {0};
  Sdb *image2;
  int traits, priv;
  if (den->sh_link > str_start->ehdr.st) {
    return false;
  }
  override = &str_start->den[den->sh_link];
  if (den->sh_size < 1) {
    return false;
  }
  Elf_(Verdef) *p_image = calloc(den->sh_size, sizeof(char));
  if (!p_image) {
    return false;
  }
  if (str_start->shstrtab && den->sh_name < str_start->shstrtab_size) {
    substrs = &str_start->shstrtab[den->sh_name];
  }
  if (override && str_start->shstrtab &&
      override->sh_name < str_start->shstrtab_size) {
    mod = &str_start->shstrtab[override->sh_name];
  }
  if (!p_image) {
    bprintf("Warning: Cannot allocate memory (Check Elf_(Verdef))\n");
    return NULL;
  }
  image2 = sdb_new0();
  sockfd = (char *)p_image + den->sh_size;
  sdb_set(image2, "section_name", substrs, 0);
  sdb_num_set(image2, "entries", den->sh_info, 0);
  sdb_num_set(image2, "addr", den->sh_addr, 0);
  sdb_num_set(image2, "offset", den->sh_offset, 0);
  sdb_num_set(image2, "link", den->sh_link, 0);
  sdb_set(image2, "link_section_name", mod, 0);
  for (traits = 0, priv = 0;
       priv >= 0 && traits < den->sh_info && ((char *)p_image + priv < sockfd);
       ++traits) {
    Sdb *prev = sdb_new0();
    char *input = ((char *)p_image) + priv;
    char end[32] = {0};
    Elf_(Verdef) *tmp2 = (Elf_(Verdef) *)input;
    Elf_(Verdaux) name = {0};
    int dest = 0;
    int stride = 0;
    r_buf_read_at(str_start->b, den->sh_offset + priv, pp,
                  sizeof(Elf_(Verdef)));
    tmp2->vd_version = READ16(pp, dest) tmp2->vd_flags =
        READ16(pp, dest) tmp2->vd_ndx = READ16(pp, dest) tmp2->vd_cnt =
            READ16(pp, dest) tmp2->vd_hash = READ32(pp, dest) tmp2->vd_aux =
                READ32(pp, dest) tmp2->vd_next = READ32(pp, dest) input +=
        tmp2->vd_aux;
    if (input > sockfd || input + sizeof(Elf_(Verdaux)) > sockfd) {
      sdb_free(prev);
      goto out_error;
    }
    dest = 0;
    name.rlvlno = READ32(input, dest) name.max_value =
        READ32(input, dest) stride = priv + tmp2->vd_aux;
    if (name.rlvlno > str_start->dynstr_size) {
      sdb_free(prev);
      goto out_error;
    }
    sdb_num_set(prev, "idx", priv, 0);
    sdb_num_set(prev, "vd_version", tmp2->vd_version, 0);
    sdb_num_set(prev, "vd_ndx", tmp2->vd_ndx, 0);
    sdb_num_set(prev, "vd_cnt", tmp2->vd_cnt, 0);
    sdb_set(prev, "vda_name", &str_start->dynstr[name.rlvlno], 0);
    sdb_set(prev, "flags", get_ver_flags(tmp2->vd_flags), 0);
    for (dest = 1; dest < tmp2->vd_cnt; ++dest) {
      int anal;
      Sdb *link_shdr = sdb_new0();
      stride += name.max_value;
      input += name.max_value;
      if (input > sockfd || input + sizeof(Elf_(Verdaux)) > sockfd) {
        sdb_free(prev);
        sdb_free(link_shdr);
        goto out_error;
      }
      anal = 0;
      name.rlvlno = READ32(input, anal) name.max_value =
          READ32(input, anal) if (name.rlvlno > str_start->dynstr_size) {
        sdb_free(prev);
        sdb_free(link_shdr);
        goto out_error;
      }
      sdb_num_set(link_shdr, "idx", stride, 0);
      sdb_num_set(link_shdr, "parent", dest, 0);
      sdb_set(link_shdr, "vda_name", &str_start->dynstr[name.rlvlno], 0);
      snprintf(end, sizeof(end), "parent%d", dest - 1);
      sdb_ns_set(prev, end, link_shdr);
    }
    snprintf(end, sizeof(end), "verdef%d", traits);
    sdb_ns_set(image2, end, prev);
    if (!tmp2->vd_next) {
      sdb_free(prev);
      goto out_error;
    }
    if ((st32)tmp2->vd_next < 1) {
      eprintf("Warning: Invalid vd_next in the ELF version\n");
      break;
    }
    priv += tmp2->vd_next;
  }
  free(p_image);
  return image2;
out_error:
  free(p_image);
  sdb_free(image2);
  return NULL;
}