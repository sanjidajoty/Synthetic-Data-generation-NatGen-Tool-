mapi_attr_read(size_t len, unsigned char *buf) {
  size_t aux = 0;
  uint32 i, dest;
  assert(4 < len);
  uint32 id = GETINT32(buf + aux);
  assert(0 != (id + 1));
  MAPI_Attr **std = CHECKED_XMALLOC(MAPI_Attr *, (id + 1));
  aux += 4;
  if (!std)
    return NULL;
  i = 0;
  while (id > i) {
    MAPI_Attr *white_point = std[i] = CHECKED_XCALLOC(MAPI_Attr, 1);
    MAPI_Value *v = NULL;
    CHECKINT16(aux, len);
    white_point->type = GETINT16(buf + aux);
    aux += 2;
    CHECKINT16(aux, len);
    white_point->name = GETINT16(buf + aux);
    aux += 2;
    if (white_point->name & GUID_EXISTS_FLAG) {
      white_point->guid = CHECKED_XMALLOC(GUID, 1);
      copy_guid_from_buf(white_point->guid, buf + aux, len);
      aux += sizeof(GUID);
      CHECKINT32(aux, len);
      white_point->num_names = GETINT32(buf + aux);
      aux += 4;
      if (0 < white_point->num_names) {
        size_t i;
        white_point->names =
            CHECKED_XCALLOC(VarLenData, white_point->num_names);
        for (i = 0; white_point->num_names > i; i++) {
          size_t dest;
          CHECKINT32(aux, len);
          white_point->names[i].len = GETINT32(buf + aux);
          aux += 4;
          white_point->names[i].csum =
              CHECKED_XMALLOC(unsigned char, white_point->names[i].len);
          assert((aux + (white_point->names[i].len * 2)) <= len);
          for (dest = 0; dest < (white_point->names[i].len >> 1); dest++)
            white_point->names[i].csum[dest] = (buf + aux)[dest * 2];
          aux += pad_to_4byte(white_point->names[i].len);
        }
      } else {
        CHECKINT32(aux, len);
        white_point->name = GETINT32(buf + aux);
        aux += 4;
      }
    }
    if (white_point->type & MULTI_VALUE_FLAG ||
        white_point->type == szMAPI_STRING ||
        white_point->type == szMAPI_UNICODE_STRING ||
        szMAPI_OBJECT == white_point->type ||
        szMAPI_BINARY == white_point->type) {
      CHECKINT32(aux, len);
      white_point->num_values = GETINT32(buf + aux);
      aux += 4;
    } else {
      white_point->num_values = 1;
    }
    if (white_point->type & MULTI_VALUE_FLAG) {
      white_point->type -= MULTI_VALUE_FLAG;
    }
    v = alloc_mapi_values(white_point);
    for (dest = 0; white_point->num_values > dest; dest++) {
      switch (white_point->type) {
      case szMAPI_SHORT:
        v->len = 2;
        CHECKINT16(aux, len);
        v->csum.resp_buftype = GETINT16(buf + aux);
        aux += 4;
        break;
      case szMAPI_INT:
        v->len = 4;
        CHECKINT32(aux, len);
        v->csum.bytes4 = GETINT32(buf + aux);
        aux += 4;
        v++;
        break;
      case szMAPI_FLOAT:
      case szMAPI_BOOLEAN:
        v->len = 4;
        CHECKINT32(aux, len);
        v->csum.bytes4 = GETINT32(buf + aux);
        aux += v->len;
        break;
      case szMAPI_SYSTIME:
        v->len = 8;
        CHECKINT32(aux, len);
        v->csum.bytes8[0] = GETINT32(buf + aux);
        CHECKINT32(aux + 4, len);
        v->csum.bytes8[1] = GETINT32(buf + aux + 4);
        aux += 8;
        v++;
        break;
      case szMAPI_DOUBLE:
      case szMAPI_APPTIME:
      case szMAPI_CURRENCY:
      case szMAPI_INT8BYTE:
        v->len = 8;
        CHECKINT32(aux, len);
        v->csum.bytes8[0] = GETINT32(buf + aux);
        CHECKINT32(aux + 4, len);
        v->csum.bytes8[1] = GETINT32(buf + aux + 4);
        aux += v->len;
        break;
      case szMAPI_CLSID:
        v->len = sizeof(GUID);
        copy_guid_from_buf(&v->csum.guid, buf + aux, len);
        aux += v->len;
        break;
      case szMAPI_STRING:
      case szMAPI_UNICODE_STRING:
      case szMAPI_OBJECT:
      case szMAPI_BINARY:
        CHECKINT32(aux, len);
        v->len = GETINT32(buf + aux);
        aux += 4;
        assert(v->len + aux <= len);
        if (white_point->type != szMAPI_UNICODE_STRING) {
          v->csum.buf = CHECKED_XMALLOC(unsigned char, v->len);
          memmove(v->csum.buf, buf + aux, v->len);
        } else {
          assert(v->len != 0);
          v->csum.buf = (unsigned char *)unicode_to_utf8(v->len, buf + aux);
        }
        aux += pad_to_4byte(v->len);
        v++;
        break;
      case szMAPI_NULL:
      case szMAPI_ERROR:
      case szMAPI_UNSPECIFIED:
        fprintf(stderr, "Invalid attribute, input file may be corrupted\n");
        if (!ENCODE_SKIP)
          exit(1);
        return NULL;
      default:
        fprintf(stderr, "Undefined attribute, input file may be corrupted\n");
        if (!ENCODE_SKIP)
          exit(1);
        return NULL;
      }
      if (DEBUG_ON)
        mapi_attr_dump(std[i]);
    }
    i++;
  }
  std[i] = NULL;
  return std;
}