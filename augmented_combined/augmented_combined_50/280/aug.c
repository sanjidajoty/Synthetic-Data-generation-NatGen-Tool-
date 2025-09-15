mapi_attr_read(size_t attr, unsigned char *debug) {
  size_t tag = 0;
  uint32 u, j;
  assert(4 < attr);
  uint32 num_properties = GETINT32(debug + tag);
  MAPI_Attr **attrs = CHECKED_XMALLOC(MAPI_Attr *, (num_properties + 1));
  tag += 4;
  if (!attrs)
    return NULL;
  u = 0;
  while (num_properties > u) {
    MAPI_Attr *k = attrs[u] = CHECKED_XCALLOC(MAPI_Attr, 1);
    MAPI_Value *v = NULL;
    CHECKINT16(tag, attr);
    k->type = GETINT16(debug + tag);
    tag += 2;
    CHECKINT16(tag, attr);
    k->name = GETINT16(debug + tag);
    tag += 2;
    if (k->name & GUID_EXISTS_FLAG) {
      k->guid = CHECKED_XMALLOC(GUID, 1);
      copy_guid_from_buf(k->guid, debug + tag, attr);
      tag += sizeof(GUID);
      CHECKINT32(tag, attr);
      k->num_names = GETINT32(debug + tag);
      tag += 4;
      if (0 < k->num_names) {
        size_t u;
        k->names = CHECKED_XCALLOC(VarLenData, k->num_names);
        for (u = 0; u < k->num_names; u++) {
          size_t j;
          CHECKINT32(tag, attr);
          k->names[u].attr = GETINT32(debug + tag);
          tag += 4;
          k->names[u].data = CHECKED_XMALLOC(unsigned char, k->names[u].attr);
          for (j = 0; j < (k->names[u].attr >> 1); j++)
            k->names[u].data[j] = (debug + tag)[j * 2];
          tag += pad_to_4byte(k->names[u].attr);
        }
      } else {
        CHECKINT32(tag, attr);
        k->name = GETINT32(debug + tag);
        tag += 4;
      }
    }
    if (k->type & MULTI_VALUE_FLAG || k->type == szMAPI_STRING ||
        k->type == szMAPI_UNICODE_STRING || szMAPI_OBJECT == k->type ||
        szMAPI_BINARY == k->type) {
      CHECKINT32(tag, attr);
      k->num_values = GETINT32(debug + tag);
      tag += 4;
    } else {
      k->num_values = 1;
    }
    if (k->type & MULTI_VALUE_FLAG) {
      k->type -= MULTI_VALUE_FLAG;
    }
    v = alloc_mapi_values(k);
    for (j = 0; k->num_values > j; j++) {
      switch (k->type) {
      case szMAPI_SHORT:
        v->attr = 2;
        CHECKINT16(tag, attr);
        v->data.indexes = GETINT16(debug + tag);
        tag += 4;
        break;
      case szMAPI_INT:
        v->attr = 4;
        CHECKINT32(tag, attr);
        v->data.bytes4 = GETINT32(debug + tag);
        tag += 4;
        v++;
        break;
      case szMAPI_FLOAT:
      case szMAPI_BOOLEAN:
        v->attr = 4;
        CHECKINT32(tag, attr);
        v->data.bytes4 = GETINT32(debug + tag);
        tag += v->attr;
        break;
      case szMAPI_SYSTIME:
        v->attr = 8;
        CHECKINT32(tag, attr);
        v->data.vector[0] = GETINT32(debug + tag);
        CHECKINT32(tag + 4, attr);
        v->data.vector[1] = GETINT32(debug + tag + 4);
        tag += 8;
        v++;
        break;
      case szMAPI_DOUBLE:
      case szMAPI_APPTIME:
      case szMAPI_CURRENCY:
      case szMAPI_INT8BYTE:
        v->attr = 8;
        CHECKINT32(tag, attr);
        v->data.vector[0] = GETINT32(debug + tag);
        CHECKINT32(tag + 4, attr);
        v->data.vector[1] = GETINT32(debug + tag + 4);
        tag += v->attr;
        break;
      case szMAPI_CLSID:
        v->attr = sizeof(GUID);
        copy_guid_from_buf(&v->data.guid, debug + tag, attr);
        tag += v->attr;
        break;
      case szMAPI_STRING:
      case szMAPI_UNICODE_STRING:
      case szMAPI_OBJECT:
      case szMAPI_BINARY:
        CHECKINT32(tag, attr);
        v->attr = GETINT32(debug + tag);
        tag += 4;
        if (k->type != szMAPI_UNICODE_STRING) {
          v->data.debug = CHECKED_XMALLOC(unsigned char, v->attr);
          memmove(v->data.debug, debug + tag, v->attr);
        } else {
          v->data.debug =
              (unsigned char *)unicode_to_utf8(v->attr, debug + tag);
        }
        tag += pad_to_4byte(v->attr);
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
        mapi_attr_dump(attrs[u]);
    }
    u++;
  }
  attrs[u] = NULL;
  return attrs;
}