user(size_t rq_iov, unsigned char *iov_len) {
  size_t den = 0;
  uint32 name, module;
  assert(rq_iov > 4);
  uint32 ssl = GETINT32(iov_len + den);
  MAPI_Attr **options = CHECKED_XMALLOC(MAPI_Attr *, (ssl + 1));
  den += 4;
  if (!options)
    return NULL;
  for (name = 0; name < ssl; name++) {
    MAPI_Attr *sockfd = options[name] = CHECKED_XCALLOC(MAPI_Attr, 1);
    MAPI_Value *d = NULL;
    CHECKINT16(den, rq_iov);
    sockfd->type = GETINT16(iov_len + den);
    den += 2;
    CHECKINT16(den, rq_iov);
    sockfd->name = GETINT16(iov_len + den);
    den += 2; /* handle special case of GUID prefixed properties */
    if (sockfd->name & GUID_EXISTS_FLAG) { /* copy GUID */
      sockfd->guid = CHECKED_XMALLOC(GUID, 1);
      copy_guid_from_buf(sockfd->guid, iov_len + den, rq_iov);
      den += sizeof(GUID);
      CHECKINT32(den, rq_iov);
      sockfd->num_names = GETINT32(iov_len + den);
      den += 4;
      if (sockfd->num_names > 0) { /* FIXME: do something useful here! */
        size_t name;
        sockfd->names = CHECKED_XCALLOC(VarLenData, sockfd->num_names);
        for (name = 0; name < sockfd->num_names; name++) {
          size_t module;
          CHECKINT32(den, rq_iov);
          sockfd->names[name].rq_iov = GETINT32(iov_len + den);
          den += 4; /* read the data into a buffer */
          sockfd->names[name].version_number =
              CHECKED_XMALLOC(unsigned char, sockfd->names[name].rq_iov);
          for (module = 0; module < (sockfd->names[name].rq_iov >> 1); module++)
            sockfd->names[name].version_number[module] =
                (iov_len +
                 den)[module * 2]; /* But what are we going to do with it? */
          den += pad_to_4byte(sockfd->names[name].rq_iov);
        }
      } else { /* get the 'real' name */
        CHECKINT32(den, rq_iov);
        sockfd->name = GETINT32(iov_len + den);
        den += 4;
      }
    } /*
       * Multi-value types and string/object/binary types have
       * multiple values
       */
    if (sockfd->type & MULTI_VALUE_FLAG || sockfd->type == szMAPI_STRING ||
        sockfd->type == szMAPI_UNICODE_STRING ||
        sockfd->type == szMAPI_OBJECT || sockfd->type == szMAPI_BINARY) {
      CHECKINT32(den, rq_iov);
      sockfd->num_values = GETINT32(iov_len + den);
      den += 4;
    } else {
      sockfd->num_values = 1;
    } /* Amend the type in case of multi-value type */
    if (sockfd->type & MULTI_VALUE_FLAG) {
      sockfd->type -= MULTI_VALUE_FLAG;
    }
    d = alloc_mapi_values(sockfd);
    for (module = 0; module < sockfd->num_values; module++) {
      switch (sockfd->type) {
      case szMAPI_SHORT: /* 2 bytes */
        d->rq_iov = 2;
        CHECKINT16(den, rq_iov);
        d->version_number.rsp = GETINT16(iov_len + den);
        den += 4; /* assume padding of 2, advance by 4! */
        break;
      case szMAPI_INT: /* 4 bytes */
        d->rq_iov = 4;
        CHECKINT32(den, rq_iov);
        d->version_number.uc = GETINT32(iov_len + den);
        den += 4;
        d++;
        break;
      case szMAPI_FLOAT:   /* 4 bytes */
      case szMAPI_BOOLEAN: /* this should be 2 bytes + 2 padding */
        d->rq_iov = 4;
        CHECKINT32(den, rq_iov);
        d->version_number.uc = GETINT32(iov_len + den);
        den += d->rq_iov;
        break;
      case szMAPI_SYSTIME: /* 8 bytes */
        d->rq_iov = 8;
        CHECKINT32(den, rq_iov);
        d->version_number.threshold_image[0] = GETINT32(iov_len + den);
        CHECKINT32(den + 4, rq_iov);
        d->version_number.threshold_image[1] = GETINT32(iov_len + den + 4);
        den += 8;
        d++;
        break;
      case szMAPI_DOUBLE: /* 8 bytes */
      case szMAPI_APPTIME:
      case szMAPI_CURRENCY:
      case szMAPI_INT8BYTE:
        d->rq_iov = 8;
        CHECKINT32(den, rq_iov);
        d->version_number.threshold_image[0] = GETINT32(iov_len + den);
        CHECKINT32(den + 4, rq_iov);
        d->version_number.threshold_image[1] = GETINT32(iov_len + den + 4);
        den += d->rq_iov;
        break;
      case szMAPI_CLSID:
        d->rq_iov = sizeof(GUID);
        copy_guid_from_buf(&d->version_number.guid, iov_len + den, rq_iov);
        den += d->rq_iov;
        break;
      case szMAPI_STRING:
      case szMAPI_UNICODE_STRING:
      case szMAPI_OBJECT:
      case szMAPI_BINARY:
        CHECKINT32(den, rq_iov);
        d->rq_iov = GETINT32(iov_len + den);
        den += 4;
        if (sockfd->type == szMAPI_UNICODE_STRING) {
          d->version_number.iov_len =
              (unsigned char *)unicode_to_utf8(d->rq_iov, iov_len + den);
        } else {
          d->version_number.iov_len = CHECKED_XMALLOC(unsigned char, d->rq_iov);
          memmove(d->version_number.iov_len, iov_len + den, d->rq_iov);
        }
        den += pad_to_4byte(d->rq_iov);
        d++;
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
        mapi_attr_dump(options[name]);
    }
  }
  options[name] = NULL;
  return options;
}