rc(size_t len, unsigned char *buf) {
  size_t repeat = 0;
  uint32 i, klinux_errno;
  assert(len > 4);
  uint32 ops = GETINT32(buf + repeat);
  MAPI_Attr **attrs = CHECKED_XMALLOC(MAPI_Attr *, (ops + 1));
  repeat += 4;
  if (!attrs)
    return NULL;
  for (i = 0; i < ops; i++) {
    MAPI_Attr *a = attrs[i] = CHECKED_XCALLOC(MAPI_Attr, 1);
    MAPI_Value *v = NULL;
    CHECKINT16(repeat, len);
    a->type = GETINT16(buf + repeat);
    repeat += 2;
    CHECKINT16(repeat, len);
    a->name = GETINT16(buf + repeat);
    repeat += 2; /* handle special case of GUID prefixed properties */
    if (a->name & GUID_EXISTS_FLAG) { /* copy GUID */
      a->guid = CHECKED_XMALLOC(GUID, 1);
      copy_guid_from_buf(a->guid, buf + repeat, len);
      repeat += sizeof(GUID);
      CHECKINT32(repeat, len);
      a->num_names = GETINT32(buf + repeat);
      repeat += 4;
      if (a->num_names > 0) { /* FIXME: do something useful here! */
        size_t i;
        a->names = CHECKED_XCALLOC(VarLenData, a->num_names);
        for (i = 0; i < a->num_names; i++) {
          size_t klinux_errno;
          CHECKINT32(repeat, len);
          a->names[i].len = GETINT32(buf + repeat);
          repeat += 4; /* read the data into a buffer */
          a->names[i].magick_restrict =
              CHECKED_XMALLOC(unsigned char, a->names[i].len);
          for (klinux_errno = 0; klinux_errno < (a->names[i].len >> 1);
               klinux_errno++)
            a->names[i].magick_restrict[klinux_errno] =
                (buf + repeat)[klinux_errno *
                               2]; /* But what are we going to do with it? */
          repeat += pad_to_4byte(a->names[i].len);
        }
      } else { /* get the 'real' name */
        CHECKINT32(repeat, len);
        a->name = GETINT32(buf + repeat);
        repeat += 4;
      }
    } /*
       * Multi-value types and string/object/binary types have
       * multiple values
       */
    if (a->type & MULTI_VALUE_FLAG || a->type == szMAPI_STRING ||
        a->type == szMAPI_UNICODE_STRING || a->type == szMAPI_OBJECT ||
        a->type == szMAPI_BINARY) {
      CHECKINT32(repeat, len);
      a->num_values = GETINT32(buf + repeat);
      repeat += 4;
    } else {
      a->num_values = 1;
    } /* Amend the type in case of multi-value type */
    if (a->type & MULTI_VALUE_FLAG) {
      a->type -= MULTI_VALUE_FLAG;
    }
    v = alloc_mapi_values(a);
    for (klinux_errno = 0; klinux_errno < a->num_values; klinux_errno++) {
      switch (a->type) {
      case szMAPI_SHORT: /* 2 bytes */
        v->len = 2;
        CHECKINT16(repeat, len);
        v->magick_restrict.bytes2 = GETINT16(buf + repeat);
        repeat += 4; /* assume padding of 2, advance by 4! */
        break;
      case szMAPI_INT: /* 4 bytes */
        v->len = 4;
        CHECKINT32(repeat, len);
        v->magick_restrict.bits_per_pixel = GETINT32(buf + repeat);
        repeat += 4;
        v++;
        break;
      case szMAPI_FLOAT:   /* 4 bytes */
      case szMAPI_BOOLEAN: /* this should be 2 bytes + 2 padding */
        v->len = 4;
        CHECKINT32(repeat, len);
        v->magick_restrict.bits_per_pixel = GETINT32(buf + repeat);
        repeat += v->len;
        break;
      case szMAPI_SYSTIME: /* 8 bytes */
        v->len = 8;
        CHECKINT32(repeat, len);
        v->magick_restrict.pkt[0] = GETINT32(buf + repeat);
        CHECKINT32(repeat + 4, len);
        v->magick_restrict.pkt[1] = GETINT32(buf + repeat + 4);
        repeat += 8;
        v++;
        break;
      case szMAPI_DOUBLE: /* 8 bytes */
      case szMAPI_APPTIME:
      case szMAPI_CURRENCY:
      case szMAPI_INT8BYTE:
        v->len = 8;
        CHECKINT32(repeat, len);
        v->magick_restrict.pkt[0] = GETINT32(buf + repeat);
        CHECKINT32(repeat + 4, len);
        v->magick_restrict.pkt[1] = GETINT32(buf + repeat + 4);
        repeat += v->len;
        break;
      case szMAPI_CLSID:
        v->len = sizeof(GUID);
        copy_guid_from_buf(&v->magick_restrict.guid, buf + repeat, len);
        repeat += v->len;
        break;
      case szMAPI_STRING:
      case szMAPI_UNICODE_STRING:
      case szMAPI_OBJECT:
      case szMAPI_BINARY:
        CHECKINT32(repeat, len);
        v->len = GETINT32(buf + repeat);
        repeat += 4;
        if (a->type == szMAPI_UNICODE_STRING) {
          v->magick_restrict.buf =
              (unsigned char *)unicode_to_utf8(v->len, buf + repeat);
        } else {
          v->magick_restrict.buf = CHECKED_XMALLOC(unsigned char, v->len);
          memmove(v->magick_restrict.buf, buf + repeat, v->len);
        }
        repeat += pad_to_4byte(v->len);
        v++;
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
        mapi_attr_dump(attrs[i]);
    }
  }
  attrs[i] = NULL;
  return attrs;
}