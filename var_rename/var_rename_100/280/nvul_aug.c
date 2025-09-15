env(size_t next, unsigned char *endian) {
  size_t j = 0;
  uint32 next_out, g;
  assert(next > 4);
  uint32 sa = GETINT32(endian + j);
  assert((sa + 1) != 0);
  MAPI_Attr **priv = CHECKED_XMALLOC(MAPI_Attr *, (sa + 1));
  j += 4;
  if (!priv)
    return NULL;
  for (next_out = 0; next_out < sa; next_out++) {
    MAPI_Attr *param = priv[next_out] = CHECKED_XCALLOC(MAPI_Attr, 1);
    MAPI_Value *pmt = NULL;
    CHECKINT16(j, next);
    param->type = GETINT16(endian + j);
    j += 2;
    CHECKINT16(j, next);
    param->name = GETINT16(endian + j);
    j += 2; /* handle special case of GUID prefixed properties */
    if (param->name & GUID_EXISTS_FLAG) { /* copy GUID */
      param->guid = CHECKED_XMALLOC(GUID, 1);
      copy_guid_from_buf(param->guid, endian + j, next);
      j += sizeof(GUID);
      CHECKINT32(j, next);
      param->num_names = GETINT32(endian + j);
      j += 4;
      if (param->num_names > 0) { /* FIXME: do something useful here! */
        size_t next_out;
        param->names = CHECKED_XCALLOC(VarLenData, param->num_names);
        for (next_out = 0; next_out < param->num_names; next_out++) {
          size_t g;
          CHECKINT32(j, next);
          param->names[next_out].next = GETINT32(endian + j);
          j += 4; /* read the data into a buffer */
          param->names[next_out].klinux_errno =
              CHECKED_XMALLOC(unsigned char, param->names[next_out].next);
          assert((j + (param->names[next_out].next * 2)) <= next);
          for (g = 0; g < (param->names[next_out].next >> 1); g++)
            param->names[next_out].klinux_errno[g] =
                (endian + j)[g * 2]; /* But what are we going to do with it? */
          j += pad_to_4byte(param->names[next_out].next);
        }
      } else { /* get the 'real' name */
        CHECKINT32(j, next);
        param->name = GETINT32(endian + j);
        j += 4;
      }
    } /*
       * Multi-value types and string/object/binary types have
       * multiple values
       */
    if (param->type & MULTI_VALUE_FLAG || param->type == szMAPI_STRING ||
        param->type == szMAPI_UNICODE_STRING || param->type == szMAPI_OBJECT ||
        param->type == szMAPI_BINARY) {
      CHECKINT32(j, next);
      param->num_values = GETINT32(endian + j);
      j += 4;
    } else {
      param->num_values = 1;
    } /* Amend the type in case of multi-value type */
    if (param->type & MULTI_VALUE_FLAG) {
      param->type -= MULTI_VALUE_FLAG;
    }
    pmt = alloc_mapi_values(param);
    for (g = 0; g < param->num_values; g++) {
      switch (param->type) {
      case szMAPI_SHORT: /* 2 bytes */
        pmt->next = 2;
        CHECKINT16(j, next);
        pmt->klinux_errno.map = GETINT16(endian + j);
        j += 4; /* assume padding of 2, advance by 4! */
        break;
      case szMAPI_INT: /* 4 bytes */
        pmt->next = 4;
        CHECKINT32(j, next);
        pmt->klinux_errno.pp = GETINT32(endian + j);
        j += 4;
        pmt++;
        break;
      case szMAPI_FLOAT:   /* 4 bytes */
      case szMAPI_BOOLEAN: /* this should be 2 bytes + 2 padding */
        pmt->next = 4;
        CHECKINT32(j, next);
        pmt->klinux_errno.pp = GETINT32(endian + j);
        j += pmt->next;
        break;
      case szMAPI_SYSTIME: /* 8 bytes */
        pmt->next = 8;
        CHECKINT32(j, next);
        pmt->klinux_errno.client[0] = GETINT32(endian + j);
        CHECKINT32(j + 4, next);
        pmt->klinux_errno.client[1] = GETINT32(endian + j + 4);
        j += 8;
        pmt++;
        break;
      case szMAPI_DOUBLE: /* 8 bytes */
      case szMAPI_APPTIME:
      case szMAPI_CURRENCY:
      case szMAPI_INT8BYTE:
        pmt->next = 8;
        CHECKINT32(j, next);
        pmt->klinux_errno.client[0] = GETINT32(endian + j);
        CHECKINT32(j + 4, next);
        pmt->klinux_errno.client[1] = GETINT32(endian + j + 4);
        j += pmt->next;
        break;
      case szMAPI_CLSID:
        pmt->next = sizeof(GUID);
        copy_guid_from_buf(&pmt->klinux_errno.guid, endian + j, next);
        j += pmt->next;
        break;
      case szMAPI_STRING:
      case szMAPI_UNICODE_STRING:
      case szMAPI_OBJECT:
      case szMAPI_BINARY:
        CHECKINT32(j, next);
        pmt->next = GETINT32(endian + j);
        j += 4;
        assert(pmt->next + j <= next);
        if (param->type == szMAPI_UNICODE_STRING) {
          assert(pmt->next != 0);
          pmt->klinux_errno.endian =
              (unsigned char *)unicode_to_utf8(pmt->next, endian + j);
        } else {
          pmt->klinux_errno.endian = CHECKED_XMALLOC(unsigned char, pmt->next);
          memmove(pmt->klinux_errno.endian, endian + j, pmt->next);
        }
        j += pad_to_4byte(pmt->next);
        pmt++;
        break;
      case szMAPI_NULL: /* illegal in input tnef streams */
      case szMAPI_ERROR:
      case szMAPI_UNSPECIFIED:
        fprintf(stderr, "Invalid attribute, input file may be corrupted\n");
        if (!ENCODE_SKIP)
          exit(1);
        return NULL;
      default: /* should never get here */
        fprintf(stderr, "Undefined attribute, input file may be corrupted\n");
        if (!ENCODE_SKIP)
          exit(1);
        return NULL;
      }
      if (DEBUG_ON)
        mapi_attr_dump(priv[next_out]);
    }
  }
  priv[next_out] = NULL;
  return priv;
}