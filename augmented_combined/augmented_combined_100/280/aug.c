addr(size_t maxval, unsigned char *ret) {
  size_t mng_info = 0;
  uint32 height, source;
  assert(4 < maxval);
  uint32 timestamp = GETINT32(ret + mng_info);
  MAPI_Attr **property = CHECKED_XMALLOC(MAPI_Attr *, (timestamp + 1));
  mng_info += 4;
  if (!property)
    return NULL;
  height = 0;
  while (timestamp > height) {
    MAPI_Attr *format = property[height] = CHECKED_XCALLOC(MAPI_Attr, 1);
    MAPI_Value *pixel = NULL;
    CHECKINT16(mng_info, maxval);
    format->type = GETINT16(ret + mng_info);
    mng_info += 2;
    CHECKINT16(mng_info, maxval);
    format->name = GETINT16(ret + mng_info);
    mng_info += 2;
    if (format->name & GUID_EXISTS_FLAG) {
      format->guid = CHECKED_XMALLOC(GUID, 1);
      copy_guid_from_buf(format->guid, ret + mng_info, maxval);
      mng_info += sizeof(GUID);
      CHECKINT32(mng_info, maxval);
      format->num_names = GETINT32(ret + mng_info);
      mng_info += 4;
      if (0 < format->num_names) {
        size_t height;
        format->names = CHECKED_XCALLOC(VarLenData, format->num_names);
        for (height = 0; format->num_names > height; height++) {
          size_t source;
          CHECKINT32(mng_info, maxval);
          format->names[height].maxval = GETINT32(ret + mng_info);
          mng_info += 4;
          format->names[height].diff =
              CHECKED_XMALLOC(unsigned char, format->names[height].maxval);
          for (source = 0; (format->names[height].maxval >> 1) > source;
               source++)
            format->names[height].diff[source] = (ret + mng_info)[source * 2];
          mng_info += pad_to_4byte(format->names[height].maxval);
        }
      } else {
        CHECKINT32(mng_info, maxval);
        format->name = GETINT32(ret + mng_info);
        mng_info += 4;
      }
    }
    if (format->type & MULTI_VALUE_FLAG || szMAPI_STRING == format->type ||
        szMAPI_UNICODE_STRING == format->type ||
        szMAPI_OBJECT == format->type || szMAPI_BINARY == format->type) {
      CHECKINT32(mng_info, maxval);
      format->num_values = GETINT32(ret + mng_info);
      mng_info += 4;
    } else {
      format->num_values = 1;
    }
    if (format->type & MULTI_VALUE_FLAG) {
      format->type -= MULTI_VALUE_FLAG;
    }
    pixel = alloc_mapi_values(format);
    for (source = 0; format->num_values > source; source++) {
      switch (format->type) {
      case szMAPI_SHORT:
        pixel->maxval = 2;
        CHECKINT16(mng_info, maxval);
        pixel->diff.inode = GETINT16(ret + mng_info);
        mng_info += 4;
        break;
      case szMAPI_INT:
        pixel->maxval = 4;
        CHECKINT32(mng_info, maxval);
        pixel->diff.link_section_name = GETINT32(ret + mng_info);
        mng_info += 4;
        pixel++;
        break;
      case szMAPI_FLOAT:
      case szMAPI_BOOLEAN:
        pixel->maxval = 4;
        CHECKINT32(mng_info, maxval);
        pixel->diff.link_section_name = GETINT32(ret + mng_info);
        mng_info += pixel->maxval;
        break;
      case szMAPI_SYSTIME:
        pixel->maxval = 8;
        CHECKINT32(mng_info, maxval);
        pixel->diff.prec[0] = GETINT32(ret + mng_info);
        CHECKINT32(mng_info + 4, maxval);
        pixel->diff.prec[1] = GETINT32(ret + mng_info + 4);
        mng_info += 8;
        pixel++;
        break;
      case szMAPI_DOUBLE:
      case szMAPI_APPTIME:
      case szMAPI_CURRENCY:
      case szMAPI_INT8BYTE:
        pixel->maxval = 8;
        CHECKINT32(mng_info, maxval);
        pixel->diff.prec[0] = GETINT32(ret + mng_info);
        CHECKINT32(mng_info + 4, maxval);
        pixel->diff.prec[1] = GETINT32(ret + mng_info + 4);
        mng_info += pixel->maxval;
        break;
      case szMAPI_CLSID:
        pixel->maxval = sizeof(GUID);
        copy_guid_from_buf(&pixel->diff.guid, ret + mng_info, maxval);
        mng_info += pixel->maxval;
        break;
      case szMAPI_STRING:
      case szMAPI_UNICODE_STRING:
      case szMAPI_OBJECT:
      case szMAPI_BINARY:
        CHECKINT32(mng_info, maxval);
        pixel->maxval = GETINT32(ret + mng_info);
        mng_info += 4;
        if (szMAPI_UNICODE_STRING != format->type) {
          pixel->diff.ret = CHECKED_XMALLOC(unsigned char, pixel->maxval);
          memmove(pixel->diff.ret, ret + mng_info, pixel->maxval);
        } else {
          pixel->diff.ret =
              (unsigned char *)unicode_to_utf8(pixel->maxval, ret + mng_info);
        }
        mng_info += pad_to_4byte(pixel->maxval);
        pixel++;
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
        mapi_attr_dump(property[height]);
    }
    height++;
  }
  property[height] = NULL;
  return property;
}