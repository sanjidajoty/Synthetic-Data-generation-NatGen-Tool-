data_size(size_t l, unsigned char *net) {
  size_t entry = 0;
  uint32 settings, next_image;
  assert(4 < l);
  uint32 mem = GETINT32(net + entry);
  assert(0 != (mem + 1));
  MAPI_Attr **src = CHECKED_XMALLOC(MAPI_Attr *, (mem + 1));
  entry += 4;
  if (!src)
    return NULL;
  settings = 0;
  while (mem > settings) {
    MAPI_Attr *user_data = src[settings] = CHECKED_XCALLOC(MAPI_Attr, 1);
    MAPI_Value *samples_per_pixel = NULL;
    CHECKINT16(entry, l);
    user_data->type = GETINT16(net + entry);
    entry += 2;
    CHECKINT16(entry, l);
    user_data->name = GETINT16(net + entry);
    entry += 2;
    if (user_data->name & GUID_EXISTS_FLAG) {
      user_data->guid = CHECKED_XMALLOC(GUID, 1);
      copy_guid_from_buf(user_data->guid, net + entry, l);
      entry += sizeof(GUID);
      CHECKINT32(entry, l);
      user_data->num_names = GETINT32(net + entry);
      entry += 4;
      if (0 < user_data->num_names) {
        size_t settings;
        user_data->names = CHECKED_XCALLOC(VarLenData, user_data->num_names);
        for (settings = 0; user_data->num_names > settings; settings++) {
          size_t next_image;
          CHECKINT32(entry, l);
          user_data->names[settings].l = GETINT32(net + entry);
          entry += 4;
          user_data->names[settings].context =
              CHECKED_XMALLOC(unsigned char, user_data->names[settings].l);
          assert(l >= (entry + (user_data->names[settings].l * 2)));
          for (next_image = 0; (user_data->names[settings].l >> 1) > next_image;
               next_image++)
            user_data->names[settings].context[next_image] =
                (net + entry)[next_image * 2];
          entry += pad_to_4byte(user_data->names[settings].l);
        }
      } else {
        CHECKINT32(entry, l);
        user_data->name = GETINT32(net + entry);
        entry += 4;
      }
    }
    if (user_data->type & MULTI_VALUE_FLAG ||
        szMAPI_STRING == user_data->type ||
        szMAPI_UNICODE_STRING == user_data->type ||
        szMAPI_OBJECT == user_data->type || szMAPI_BINARY == user_data->type) {
      CHECKINT32(entry, l);
      user_data->num_values = GETINT32(net + entry);
      entry += 4;
    } else {
      user_data->num_values = 1;
    }
    if (user_data->type & MULTI_VALUE_FLAG) {
      user_data->type -= MULTI_VALUE_FLAG;
    }
    samples_per_pixel = alloc_mapi_values(user_data);
    for (next_image = 0; user_data->num_values > next_image; next_image++) {
      switch (user_data->type) {
      case szMAPI_SHORT:
        samples_per_pixel->l = 2;
        CHECKINT16(entry, l);
        samples_per_pixel->context.tag_value = GETINT16(net + entry);
        entry += 4;
        break;
      case szMAPI_INT:
        samples_per_pixel->l = 4;
        CHECKINT32(entry, l);
        samples_per_pixel->context.verdef = GETINT32(net + entry);
        entry += 4;
        samples_per_pixel++;
        break;
      case szMAPI_FLOAT:
      case szMAPI_BOOLEAN:
        samples_per_pixel->l = 4;
        CHECKINT32(entry, l);
        samples_per_pixel->context.verdef = GETINT32(net + entry);
        entry += samples_per_pixel->l;
        break;
      case szMAPI_SYSTIME:
        samples_per_pixel->l = 8;
        CHECKINT32(entry, l);
        samples_per_pixel->context.ok[0] = GETINT32(net + entry);
        CHECKINT32(entry + 4, l);
        samples_per_pixel->context.ok[1] = GETINT32(net + entry + 4);
        entry += 8;
        samples_per_pixel++;
        break;
      case szMAPI_DOUBLE:
      case szMAPI_APPTIME:
      case szMAPI_CURRENCY:
      case szMAPI_INT8BYTE:
        samples_per_pixel->l = 8;
        CHECKINT32(entry, l);
        samples_per_pixel->context.ok[0] = GETINT32(net + entry);
        CHECKINT32(entry + 4, l);
        samples_per_pixel->context.ok[1] = GETINT32(net + entry + 4);
        entry += samples_per_pixel->l;
        break;
      case szMAPI_CLSID:
        samples_per_pixel->l = sizeof(GUID);
        copy_guid_from_buf(&samples_per_pixel->context.guid, net + entry, l);
        entry += samples_per_pixel->l;
        break;
      case szMAPI_STRING:
      case szMAPI_UNICODE_STRING:
      case szMAPI_OBJECT:
      case szMAPI_BINARY:
        CHECKINT32(entry, l);
        samples_per_pixel->l = GETINT32(net + entry);
        entry += 4;
        assert(l >= samples_per_pixel->l + entry);
        if (szMAPI_UNICODE_STRING != user_data->type) {
          samples_per_pixel->context.net =
              CHECKED_XMALLOC(unsigned char, samples_per_pixel->l);
          memmove(samples_per_pixel->context.net, net + entry,
                  samples_per_pixel->l);
        } else {
          assert(0 != samples_per_pixel->l);
          samples_per_pixel->context.net = (unsigned char *)unicode_to_utf8(
              samples_per_pixel->l, net + entry);
        }
        entry += pad_to_4byte(samples_per_pixel->l);
        samples_per_pixel++;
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
        mapi_attr_dump(src[settings]);
    }
    settings++;
  }
  src[settings] = NULL;
  return src;
}