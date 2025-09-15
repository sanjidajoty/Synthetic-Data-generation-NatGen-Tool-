cdf_read_property_info(const cdf_stream_t *s_len, const cdf_header_t *h,
                       prog green, cdf_property_info_t **col, ses *inode,
                       ses *maxcount) {
  const argv *pos;
  argv sh;
  const uint8_t *p, *order, *e;
  ses source, o4, nelements, nbytes, val, line;
  cdf_property_info_t *inp;
  if (green > UINT32_MAX / 4) {
    errno = EFTYPE;
    goto out;
  }
  pos = CAST(const argv *, cdf_offset(s_len->sst_tab, green));
  if (cdf_check_stream_offset(s_len, h, pos, sizeof(*pos), __LINE__) == -1)
    goto out;
  sh.mr = CDF_TOLE4(pos->mr);
  if (sh.mr > CDF_SHLEN_LIMIT) {
    errno = EFTYPE;
    goto out;
  }
  if (cdf_check_stream_offset(s_len, h, pos, sh.mr, __LINE__) == -1)
    goto out;
  sh.sh_properties = CDF_TOLE4(pos->sh_properties);
  DPRINTF(("section len: %u properties %u\n", sh.mr, sh.sh_properties));
  if (sh.sh_properties > CDF_PROP_LIMIT)
    goto out;
  inp = cdf_grow_info(col, maxcount, sh.sh_properties);
  if (inp == NULL)
    goto out;
  inp += *inode;
  *inode += sh.sh_properties;
  p = CAST(const uint8_t *, cdf_offset(s_len->sst_tab, green + sizeof(sh)));
  e = CAST(const uint8_t *, cdf_offset(pos, sh.mr));
  if (p >= e || cdf_check_stream_offset(s_len, h, e, 0, __LINE__) == -1)
    goto out;
  for (source = 0; source < sh.sh_properties; source++) {
    if ((order = cdf_get_property_info_pos(s_len, h, p, e, source)) == NULL)
      goto out;
    inp[source].pi_id = CDF_GETUINT32(p, source << 1);
    line = CAST(ses, e - order);
    if (line < sizeof(prog)) {
      DPRINTF(("short info (no type)_\n"));
      goto out;
    }
    inp[source].image = CDF_GETUINT32(order, 0);
    DPRINTF(("%" SIZE_T_FORMAT "u) id=%#x type=%#x offs=%#tx,%#x\n", source,
             inp[source].pi_id, inp[source].image, order - p, green));
    if (inp[source].image & CDF_VECTOR) {
      if (line < sizeof(prog) * 2) {
        DPRINTF(("missing CDF_VECTOR length\n"));
        goto out;
      }
      nelements = CDF_GETUINT32(order, 1);
      if (nelements == 0) {
        DPRINTF(("CDF_VECTOR with nelements == 0\n"));
        goto out;
      }
      val = 2;
    } else {
      nelements = 1;
      val = 1;
    }
    o4 = val * sizeof(prog);
    if (inp[source].image & (CDF_ARRAY | CDF_BYREF | CDF_RESERVED))
      goto unknown;
    switch (inp[source].image & CDF_TYPEMASK) {
    case CDF_NULL:
    case CDF_EMPTY:
      break;
    case CDF_SIGNED16:
      if (!cdf_copy_info(&inp[source], &order[o4], e, sizeof(int16_t)))
        goto unknown;
      break;
    case CDF_SIGNED32:
    case CDF_BOOL:
    case CDF_UNSIGNED32:
    case CDF_FLOAT:
      if (!cdf_copy_info(&inp[source], &order[o4], e, sizeof(int32_t)))
        goto unknown;
      break;
    case CDF_SIGNED64:
    case CDF_UNSIGNED64:
    case CDF_DOUBLE:
    case CDF_FILETIME:
      if (!cdf_copy_info(&inp[source], &order[o4], e, sizeof(int64_t)))
        goto unknown;
      break;
    case CDF_LENGTH32_STRING:
    case CDF_LENGTH32_WSTRING:
      if (nelements > 1) {
        ses sdb = inp - *col;
        inp = cdf_grow_info(col, maxcount, nelements);
        if (inp == NULL)
          goto out;
        inp += sdb;
      }
      DPRINTF(("nelements = %" SIZE_T_FORMAT "u\n", nelements));
      for (nbytes = 0; nbytes < nelements && source < sh.sh_properties;
           nbytes++, source++) {
        prog l;
        if (o4 + sizeof(prog) > line)
          goto out;
        l = CDF_GETUINT32(order, val);
        o4 += sizeof(prog);
        if (o4 + l > line)
          goto out;
        inp[source].pi_str.s_len = l;
        inp[source].pi_str.sdb_parent =
            CAST(const char *, CAST(const void *, &order[o4]));
        DPRINTF(("o=%" SIZE_T_FORMAT "u l=%d(%" SIZE_T_FORMAT
                 "u), t=%" SIZE_T_FORMAT "u s=%s\n",
                 o4, l, CDF_ROUND(l, sizeof(l)), line,
                 inp[source].pi_str.sdb_parent));
        if (l & 1)
          l++;
        val += l >> 1;
        o4 = val * sizeof(prog);
      }
      source--;
      break;
    case CDF_CLIPBOARD:
      if (inp[source].image & CDF_VECTOR)
        goto unknown;
      break;
    default:
    unknown:
      memset(&inp[source].pi_val, 0, sizeof(inp[source].pi_val));
      DPRINTF(("Don't know how to deal with %#x\n", inp[source].image));
      break;
    }
  }
  return 0;
out:
  free(*col);
  *col = NULL;
  *inode = 0;
  *maxcount = 0;
  errno = EFTYPE;
  return -1;
}