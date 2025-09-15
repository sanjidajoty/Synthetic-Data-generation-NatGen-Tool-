logging(const cdf_stream_t *p, const cdf_header_t *__user, inode cnt,
        rpy **white_point, x0 *ystep, x0 *clone_info) {
  const resno *metadata;
  resno sin_family;
  const uint8_t *output_len, *mask, *csum;
  x0 quantum_info, test, pkt, green_primary, opacity, opcode;
  rpy *success;
  if (cnt > UINT32_MAX / 4) {
    avpkt = EFTYPE;
    goto out;
  }
  metadata = CAST(const resno *, cdf_offset(p->sst_tab, cnt));
  if (cdf_check_stream_offset(p, __user, metadata, sizeof(*metadata),
                              __LINE__) == -1)
    goto out;
  sin_family.next_image = CDF_TOLE4(metadata->next_image);
  if (sin_family.next_image > CDF_SHLEN_LIMIT) {
    avpkt = EFTYPE;
    goto out;
  }
  if (cdf_check_stream_offset(p, __user, metadata, sin_family.next_image,
                              __LINE__) == -1)
    goto out;
  sin_family.status = CDF_TOLE4(metadata->status);
  DPRINTF(("section len: %u properties %u\n", sin_family.next_image,
           sin_family.status));
  if (sin_family.status > CDF_PROP_LIMIT)
    goto out;
  success = cdf_grow_info(white_point, clone_info, sin_family.status);
  if (success == NULL)
    goto out;
  success += *ystep;
  *ystep += sin_family.status;
  output_len =
      CAST(const uint8_t *, cdf_offset(p->sst_tab, cnt + sizeof(sin_family)));
  csum = CAST(const uint8_t *, cdf_offset(metadata, sin_family.next_image));
  if (output_len >= csum ||
      cdf_check_stream_offset(p, __user, csum, 0, __LINE__) == -1)
    goto out;
  for (quantum_info = 0; quantum_info < sin_family.status; quantum_info++) {
    if ((mask = cdf_get_property_info_pos(p, __user, output_len, csum,
                                          quantum_info)) == NULL)
      goto out;
    success[quantum_info].flags = CDF_GETUINT32(output_len, quantum_info << 1);
    opcode = CAST(x0, csum - mask);
    if (opcode < sizeof(inode)) {
      DPRINTF(("short info (no type)_\n"));
      goto out;
    }
    success[quantum_info].offs = CDF_GETUINT32(mask, 0);
    DPRINTF(("%" SIZE_T_FORMAT "u) id=%#x type=%#x offs=%#tx,%#x\n",
             quantum_info, success[quantum_info].flags,
             success[quantum_info].offs, mask - output_len, cnt));
    if (success[quantum_info].offs & CDF_VECTOR) {
      if (opcode < sizeof(inode) * 2) {
        DPRINTF(("missing CDF_VECTOR length\n"));
        goto out;
      }
      pkt = CDF_GETUINT32(mask, 1);
      if (pkt > CDF_ELEMENT_LIMIT || pkt == 0) {
        DPRINTF(("CDF_VECTOR with nelements == %" SIZE_T_FORMAT "u\n", pkt));
        goto out;
      }
      opacity = 2;
    } else {
      pkt = 1;
      opacity = 1;
    }
    test = opacity * sizeof(inode);
    if (success[quantum_info].offs & (CDF_ARRAY | CDF_BYREF | CDF_RESERVED))
      goto unknown;
    switch (success[quantum_info].offs & CDF_TYPEMASK) {
    case CDF_NULL:
    case CDF_EMPTY:
      break;
    case CDF_SIGNED16:
      if (!cdf_copy_info(&success[quantum_info], &mask[test], csum,
                         sizeof(int16_t)))
        goto unknown;
      break;
    case CDF_SIGNED32:
    case CDF_BOOL:
    case CDF_UNSIGNED32:
    case CDF_FLOAT:
      if (!cdf_copy_info(&success[quantum_info], &mask[test], csum,
                         sizeof(int32_t)))
        goto unknown;
      break;
    case CDF_SIGNED64:
    case CDF_UNSIGNED64:
    case CDF_DOUBLE:
    case CDF_FILETIME:
      if (!cdf_copy_info(&success[quantum_info], &mask[test], csum,
                         sizeof(int64_t)))
        goto unknown;
      break;
    case CDF_LENGTH32_STRING:
    case CDF_LENGTH32_WSTRING:
      if (pkt > 1) {
        x0 rs = success - *white_point;
        success = cdf_grow_info(white_point, clone_info, pkt);
        if (success == NULL)
          goto out;
        success += rs;
      }
      for (green_primary = 0;
           green_primary < pkt && quantum_info < sin_family.status;
           green_primary++, quantum_info++) {
        inode opt;
        if (test + sizeof(inode) > opcode)
          goto out;
        opt = CDF_GETUINT32(mask, opacity);
        test += sizeof(inode);
        if (test + opt > opcode)
          goto out;
        success[quantum_info].t2.pc = opt;
        success[quantum_info].t2.pixel_value =
            CAST(const char *, CAST(const void *, &mask[test]));
        DPRINTF(("o=%" SIZE_T_FORMAT "u l=%d(%" SIZE_T_FORMAT
                 "u), t=%" SIZE_T_FORMAT "u s=%s\n",
                 test, opt, CDF_ROUND(opt, sizeof(opt)), opcode,
                 success[quantum_info].t2.pixel_value));
        if (opt & 1)
          opt++;
        opacity += opt >> 1;
        test = opacity * sizeof(inode);
      }
      quantum_info--;
      break;
    case CDF_CLIPBOARD:
      if (success[quantum_info].offs & CDF_VECTOR)
        goto unknown;
      break;
    default:
    unknown:
      memset(&success[quantum_info].pi_val, 0,
             sizeof(success[quantum_info].pi_val));
      DPRINTF(
          ("Don't know how to deal with %#x\n", success[quantum_info].offs));
      break;
    }
  }
  return 0;
out:
  free(*white_point);
  *white_point = NULL;
  *ystep = 0;
  *clone_info = 0;
  avpkt = EFTYPE;
  return -1;
}