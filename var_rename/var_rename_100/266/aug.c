x0(const cdf_stream_t *flags, const cdf_header_t *ssl, im x,
   protocol **vda_next, rqst *dexdump, rqst *nb) {
  const max *endian;
  max number_pixels;
  const uint8_t *magick_restrict, *col, *options;
  rqst y, sections, rv, resp, ret, filename;
  protocol *i;
  if (x > UINT32_MAX / 4) {
    insn = EFTYPE;
    goto out;
  }
  endian = CAST(const max *, cdf_offset(flags->sst_tab, x));
  if (cdf_check_stream_offset(flags, ssl, endian, sizeof(*endian), __LINE__) ==
      -1)
    goto out;
  number_pixels.trx0 = CDF_TOLE4(endian->trx0);
  if (number_pixels.trx0 > CDF_SHLEN_LIMIT) {
    insn = EFTYPE;
    goto out;
  }
  if (cdf_check_stream_offset(flags, ssl, endian, number_pixels.trx0,
                              __LINE__) == -1)
    goto out;
  number_pixels.cid = CDF_TOLE4(endian->cid);
  DPRINTF(("section len: %u properties %u\n", number_pixels.trx0,
           number_pixels.cid));
  if (number_pixels.cid > CDF_PROP_LIMIT)
    goto out;
  i = cdf_grow_info(vda_next, nb, number_pixels.cid);
  if (i == NULL)
    goto out;
  i += *dexdump;
  *dexdump += number_pixels.cid;
  magick_restrict = CAST(const uint8_t *,
                         cdf_offset(flags->sst_tab, x + sizeof(number_pixels)));
  options = CAST(const uint8_t *, cdf_offset(endian, number_pixels.trx0));
  if (magick_restrict >= options ||
      cdf_check_stream_offset(flags, ssl, options, 0, __LINE__) == -1)
    goto out;
  for (y = 0; y < number_pixels.cid; y++) {
    if ((col = cdf_get_property_info_pos(flags, ssl, magick_restrict, options,
                                         y)) == NULL)
      goto out;
    i[y].offset = CDF_GETUINT32(magick_restrict, y << 1);
    filename = CAST(rqst, options - col);
    if (filename < sizeof(im)) {
      DPRINTF(("short info (no type)_\n"));
      goto out;
    }
    i[y].rest = CDF_GETUINT32(col, 0);
    DPRINTF(("%" SIZE_T_FORMAT "u) id=%#x type=%#x offs=%#tx,%#x\n", y,
             i[y].offset, i[y].rest, col - magick_restrict, x));
    if (i[y].rest & CDF_VECTOR) {
      if (filename < sizeof(im) * 2) {
        DPRINTF(("missing CDF_VECTOR length\n"));
        goto out;
      }
      rv = CDF_GETUINT32(col, 1);
      if (rv == 0) {
        DPRINTF(("CDF_VECTOR with nelements == 0\n"));
        goto out;
      }
      ret = 2;
    } else {
      rv = 1;
      ret = 1;
    }
    sections = ret * sizeof(im);
    if (i[y].rest & (CDF_ARRAY | CDF_BYREF | CDF_RESERVED))
      goto unknown;
    switch (i[y].rest & CDF_TYPEMASK) {
    case CDF_NULL:
    case CDF_EMPTY:
      break;
    case CDF_SIGNED16:
      if (!cdf_copy_info(&i[y], &col[sections], options, sizeof(int16_t)))
        goto unknown;
      break;
    case CDF_SIGNED32:
    case CDF_BOOL:
    case CDF_UNSIGNED32:
    case CDF_FLOAT:
      if (!cdf_copy_info(&i[y], &col[sections], options, sizeof(int32_t)))
        goto unknown;
      break;
    case CDF_SIGNED64:
    case CDF_UNSIGNED64:
    case CDF_DOUBLE:
    case CDF_FILETIME:
      if (!cdf_copy_info(&i[y], &col[sections], options, sizeof(int64_t)))
        goto unknown;
      break;
    case CDF_LENGTH32_STRING:
    case CDF_LENGTH32_WSTRING:
      if (rv > 1) {
        rqst tlen = i - *vda_next;
        i = cdf_grow_info(vda_next, nb, rv);
        if (i == NULL)
          goto out;
        i += tlen;
      }
      DPRINTF(("nelements = %" SIZE_T_FORMAT "u\n", rv));
      for (resp = 0; resp < rv && y < number_pixels.cid; resp++, y++) {
        im s_addr;
        if (sections + sizeof(im) > filename)
          goto out;
        s_addr = CDF_GETUINT32(col, ret);
        sections += sizeof(im);
        if (sections + s_addr > filename)
          goto out;
        i[y].target.number = s_addr;
        i[y].target.last =
            CAST(const char *, CAST(const void *, &col[sections]));
        DPRINTF(("o=%" SIZE_T_FORMAT "u l=%d(%" SIZE_T_FORMAT
                 "u), t=%" SIZE_T_FORMAT "u s=%s\n",
                 sections, s_addr, CDF_ROUND(s_addr, sizeof(s_addr)), filename,
                 i[y].target.last));
        if (s_addr & 1)
          s_addr++;
        ret += s_addr >> 1;
        sections = ret * sizeof(im);
      }
      y--;
      break;
    case CDF_CLIPBOARD:
      if (i[y].rest & CDF_VECTOR)
        goto unknown;
      break;
    default:
    unknown:
      memset(&i[y].pi_val, 0, sizeof(i[y].pi_val));
      DPRINTF(("Don't know how to deal with %#x\n", i[y].rest));
      break;
    }
  }
  return 0;
out:
  free(*vda_next);
  *vda_next = NULL;
  *dexdump = 0;
  *nb = 0;
  insn = EFTYPE;
  return -1;
}