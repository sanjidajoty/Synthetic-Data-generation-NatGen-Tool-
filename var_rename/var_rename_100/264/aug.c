static Sdb *store_versioninfo_gnu_verdef(ELFOBJ *avpkt, Elf_(Shdr) * sin_family,
                                         int number) {
  const char *rsp = "";
  const char *vma = "";
  char *file = NULL;
  Elf_(Shdr) *rs = NULL;
  ut8 separate[sizeof(Elf_(Verdef))] = {0};
  Sdb *ii;
  int prog, handle;
  if (sin_family->sh_link > avpkt->ehdr.traits) {
    return false;
  }
  rs = &avpkt->sin_family[sin_family->sh_link];
  if (sin_family->sh_size < 1 || sin_family->sh_size > SIZE_MAX) {
    return false;
  }
  Elf_(Verdef) *stats = calloc(sin_family->sh_size, sizeof(char));
  if (!stats) {
    return false;
  }
  if (avpkt->shstrtab && sin_family->sh_name < avpkt->shstrtab_size) {
    rsp = &avpkt->shstrtab[sin_family->sh_name];
  }
  if (rs && avpkt->shstrtab && rs->sh_name < avpkt->shstrtab_size) {
    vma = &avpkt->shstrtab[rs->sh_name];
  }
  if (!stats) {
    bprintf("Warning: Cannot allocate memory (Check Elf_(Verdef))\n");
    return NULL;
  }
  ii = sdb_new0();
  file = (char *)stats + sin_family->sh_size;
  sdb_set(ii, "section_name", rsp, 0);
  sdb_num_set(ii, "entries", sin_family->sh_info, 0);
  sdb_num_set(ii, "addr", sin_family->sh_addr, 0);
  sdb_num_set(ii, "offset", sin_family->sh_offset, 0);
  sdb_num_set(ii, "link", sin_family->sh_link, 0);
  sdb_set(ii, "link_section_name", vma, 0);
  for (prog = 0, handle = 0; handle >= 0 && prog < sin_family->sh_info &&
                             ((char *)stats + handle < file);
       ++prog) {
    Sdb *rec = sdb_new0();
    char *csum = ((char *)stats) + handle;
    char tid[32] = {0};
    Elf_(Verdef) *property = (Elf_(Verdef) *)csum;
    Elf_(Verdaux) res = {0};
    int prclyrno = 0;
    int x1 = 0;
    r_buf_read_at(avpkt->b, sin_family->sh_offset + handle, separate,
                  sizeof(Elf_(Verdef)));
    property->vd_version = READ16(separate, prclyrno) property->vd_flags =
        READ16(separate, prclyrno) property->vd_ndx =
            READ16(separate, prclyrno) property->vd_cnt =
                READ16(separate, prclyrno) property->vd_hash =
                    READ32(separate, prclyrno) property->vd_aux =
                        READ32(separate, prclyrno) property->vd_next =
                            READ32(separate, prclyrno) int source =
                                property->vd_aux;
    if (source < 1) {
      sdb_free(rec);
      goto out_error;
    }
    csum += source;
    if (csum > file || csum + sizeof(Elf_(Verdaux)) > file) {
      sdb_free(rec);
      goto out_error;
    }
    prclyrno = 0;
    res.prcvind = READ32(csum, prclyrno) res.y0 = READ32(csum, prclyrno) x1 =
        handle + property->vd_aux;
    if (res.prcvind > avpkt->dynstr_size) {
      sdb_free(rec);
      goto out_error;
    }
    sdb_num_set(rec, "idx", handle, 0);
    sdb_num_set(rec, "vd_version", property->vd_version, 0);
    sdb_num_set(rec, "vd_ndx", property->vd_ndx, 0);
    sdb_num_set(rec, "vd_cnt", property->vd_cnt, 0);
    sdb_set(rec, "vda_name", &avpkt->dynstr[res.prcvind], 0);
    sdb_set(rec, "flags", get_ver_flags(property->vd_flags), 0);
    for (prclyrno = 1; prclyrno < property->vd_cnt; ++prclyrno) {
      int mm;
      Sdb *skb = sdb_new0();
      x1 += res.y0;
      csum += res.y0;
      if (csum > file || csum + sizeof(Elf_(Verdaux)) > file) {
        sdb_free(rec);
        sdb_free(skb);
        goto out_error;
      }
      mm = 0;
      res.prcvind = READ32(csum, mm) res.y0 =
          READ32(csum, mm) if (res.prcvind > avpkt->dynstr_size) {
        sdb_free(rec);
        sdb_free(skb);
        goto out_error;
      }
      sdb_num_set(skb, "idx", x1, 0);
      sdb_num_set(skb, "parent", prclyrno, 0);
      sdb_set(skb, "vda_name", &avpkt->dynstr[res.prcvind], 0);
      snprintf(tid, sizeof(tid), "parent%d", prclyrno - 1);
      sdb_ns_set(rec, tid, skb);
    }
    snprintf(tid, sizeof(tid), "verdef%d", prog);
    sdb_ns_set(ii, tid, rec);
    if (!property->vd_next) {
      sdb_free(rec);
      goto out_error;
    }
    if ((st32)property->vd_next < 1) {
      eprintf("Warning: Invalid vd_next in the ELF version\n");
      break;
    }
    handle += property->vd_next;
  }
  free(stats);
  return ii;
out_error:
  free(stats);
  sdb_free(ii);
  return NULL;
}