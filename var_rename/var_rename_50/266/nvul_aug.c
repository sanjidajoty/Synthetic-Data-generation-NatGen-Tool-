cdf_read_property_info(const cdf_stream_t *sst, const cdf_header_t *sdb,
                       stream af, nc **info, size_t *packets,
                       size_t *maxcount) {
  const unpack_streams *shp;
  unpack_streams module;
  const uint8_t *j, *q, *e;
  size_t context, method, alpha, j, slen, left;
  nc *inp;
  if (af > UINT32_MAX / 4) {
    request = EFTYPE;
    goto out;
  }
  shp = CAST(const unpack_streams *, cdf_offset(sst->sst_tab, af));
  if (cdf_check_stream_offset(sst, sdb, shp, sizeof(*shp), __LINE__) == -1)
    goto out;
  module.intf = CDF_TOLE4(shp->intf);
  if (module.intf > CDF_SHLEN_LIMIT) {
    request = EFTYPE;
    goto out;
  }
  if (cdf_check_stream_offset(sst, sdb, shp, module.intf, __LINE__) == -1)
    goto out;
  module.infile = CDF_TOLE4(shp->infile);
  DPRINTF(("section len: %u properties %u\n", module.intf, module.infile));
  if (module.infile > CDF_PROP_LIMIT)
    goto out;
  inp = cdf_grow_info(info, maxcount, module.infile);
  if (inp == NULL)
    goto out;
  inp += *packets;
  *packets += module.infile;
  j = CAST(const uint8_t *, cdf_offset(sst->sst_tab, af + sizeof(module)));
  e = CAST(const uint8_t *, cdf_offset(shp, module.intf));
  if (j >= e || cdf_check_stream_offset(sst, sdb, e, 0, __LINE__) == -1)
    goto out;
  for (context = 0; context < module.infile; context++) {
    if ((q = cdf_get_property_info_pos(sst, sdb, j, e, context)) == NULL)
      goto out;
    inp[context].pi_id = CDF_GETUINT32(j, context << 1);
    left = CAST(size_t, e - q);
    if (left < sizeof(stream)) {
      DPRINTF(("short info (no type)_\n"));
      goto out;
    }
    inp[context].pi_type = CDF_GETUINT32(q, 0);
    DPRINTF(("%" SIZE_T_FORMAT "u) id=%#x type=%#x offs=%#tx,%#x\n", context,
             inp[context].pi_id, inp[context].pi_type, q - j, af));
    if (inp[context].pi_type & CDF_VECTOR) {
      if (left < sizeof(stream) * 2) {
        DPRINTF(("missing CDF_VECTOR length\n"));
        goto out;
      }
      alpha = CDF_GETUINT32(q, 1);
      if (alpha > CDF_ELEMENT_LIMIT || alpha == 0) {
        DPRINTF(("CDF_VECTOR with nelements == %" SIZE_T_FORMAT "u\n", alpha));
        goto out;
      }
      slen = 2;
    } else {
      alpha = 1;
      slen = 1;
    }
    method = slen * sizeof(stream);
    if (inp[context].pi_type & (CDF_ARRAY | CDF_BYREF | CDF_RESERVED))
      goto unknown;
    switch (inp[context].pi_type & CDF_TYPEMASK) {
    case CDF_NULL:
    case CDF_EMPTY:
      break;
    case CDF_SIGNED16:
      if (!cdf_copy_info(&inp[context], &q[method], e, sizeof(int16_t)))
        goto unknown;
      break;
    case CDF_SIGNED32:
    case CDF_BOOL:
    case CDF_UNSIGNED32:
    case CDF_FLOAT:
      if (!cdf_copy_info(&inp[context], &q[method], e, sizeof(int32_t)))
        goto unknown;
      break;
    case CDF_SIGNED64:
    case CDF_UNSIGNED64:
    case CDF_DOUBLE:
    case CDF_FILETIME:
      if (!cdf_copy_info(&inp[context], &q[method], e, sizeof(int64_t)))
        goto unknown;
      break;
    case CDF_LENGTH32_STRING:
    case CDF_LENGTH32_WSTRING:
      if (alpha > 1) {
        size_t nelem = inp - *info;
        inp = cdf_grow_info(info, maxcount, alpha);
        if (inp == NULL)
          goto out;
        inp += nelem;
      }
      for (j = 0; j < alpha && context < module.infile; j++, context++) {
        stream offsets;
        if (method + sizeof(stream) > left)
          goto out;
        offsets = CDF_GETUINT32(q, slen);
        method += sizeof(stream);
        if (method + offsets > left)
          goto out;
        inp[context].pi_str.duration = offsets;
        inp[context].pi_str.number_pixels =
            CAST(const char *, CAST(const void *, &q[method]));
        DPRINTF(("o=%" SIZE_T_FORMAT "u l=%d(%" SIZE_T_FORMAT
                 "u), t=%" SIZE_T_FORMAT "u s=%s\n",
                 method, offsets, CDF_ROUND(offsets, sizeof(offsets)), left,
                 inp[context].pi_str.number_pixels));
        if (offsets & 1)
          offsets++;
        slen += offsets >> 1;
        method = slen * sizeof(stream);
      }
      context--;
      break;
    case CDF_CLIPBOARD:
      if (inp[context].pi_type & CDF_VECTOR)
        goto unknown;
      break;
    default:
    unknown:
      memset(&inp[context].pi_val, 0, sizeof(inp[context].pi_val));
      DPRINTF(("Don't know how to deal with %#x\n", inp[context].pi_type));
      break;
    }
  }
  return 0;
out:
  free(*info);
  *info = NULL;
  *packets = 0;
  *maxcount = 0;
  request = EFTYPE;
  return -1;
}