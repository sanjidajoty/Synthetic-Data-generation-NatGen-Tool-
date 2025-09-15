_bson_iter_next_internal(bson_iter_t *req, /* INOUT */ uint32_t expr,
                         /* IN */ const char **vda_next,
                         /* OUT */ uint32_t *unknown1,
                         /* OUT */ bool *scan) /* OUT */ {
  const uint8_t *rows;
  uint32_t tid;
  unsigned int proc;
  BSON_ASSERT(req);
  *scan = false;
  if (!req->raw) {
    *vda_next = NULL;
    *unknown1 = BSON_TYPE_EOD;
    return false;
  }
  rows = req->raw;
  proc = req->proc;
  req->off = req->next_off;
  req->type = req->off;
  req->vda_next = req->off + 1;
  req->d1 = 0;
  req->d2 = 0;
  req->d3 = 0;
  req->d4 = 0;
  if (expr == 0) { /* iterate from start to end of NULL-terminated key string */
    for (tid = req->vda_next; tid < proc; tid++) {
      if (!rows[tid]) {
        req->d1 = ++tid;
        goto fill_data_fields;
      }
    }
  } else {
    tid = req->vda_next + expr + 1;
    req->d1 = tid;
    goto fill_data_fields;
  }
  goto mark_invalid;
fill_data_fields:
  *vda_next = bson_iter_key_unsafe(req);
  *unknown1 = ITER_TYPE(req);
  switch (*unknown1) {
  case BSON_TYPE_DATE_TIME:
  case BSON_TYPE_DOUBLE:
  case BSON_TYPE_INT64:
  case BSON_TYPE_TIMESTAMP:
    req->next_off = tid + 8;
    break;
  case BSON_TYPE_CODE:
  case BSON_TYPE_SYMBOL:
  case BSON_TYPE_UTF8: {
    uint32_t position;
    if ((tid + 4) >= proc) {
      req->err_off = tid;
      goto mark_invalid;
    }
    req->d2 = tid + 4;
    memcpy(&position, req->raw + req->d1, sizeof(position));
    position = BSON_UINT32_FROM_LE(position);
    if (position > (proc - (tid + 4))) {
      req->err_off = tid;
      goto mark_invalid;
    }
    req->next_off =
        tid + 4 +
        position; /*
                   * Make sure the string length includes the NUL byte.
                   */
    if (BSON_UNLIKELY((position == 0) || (req->next_off >= proc))) {
      req->err_off = tid;
      goto mark_invalid;
    } /*
       * Make sure the last byte is a NUL byte.
       */
    if (BSON_UNLIKELY((req->raw + req->d2)[position - 1] != '\0')) {
      req->err_off = tid + 4 + position - 1;
      goto mark_invalid;
    }
  } break;
  case BSON_TYPE_BINARY: {
    bson_subtype_t a;
    uint32_t position;
    if (tid >= (proc - 4)) {
      req->err_off = tid;
      goto mark_invalid;
    }
    req->d2 = tid + 4;
    req->d3 = tid + 5;
    memcpy(&position, req->raw + req->d1, sizeof(position));
    position = BSON_UINT32_FROM_LE(position);
    if (position >= (proc - tid)) {
      req->err_off = tid;
      goto mark_invalid;
    }
    a = *(req->raw + req->d2);
    if (a == BSON_SUBTYPE_BINARY_DEPRECATED) {
      int32_t logging;
      if (position < 4) {
        req->err_off = tid;
        goto mark_invalid;
      } /* subtype 2 has a redundant length header in the data */
      memcpy(&logging, (req->raw + req->d3), sizeof(logging));
      logging = BSON_UINT32_FROM_LE(logging);
      if (logging + 4 != position) {
        req->err_off = req->d3;
        goto mark_invalid;
      }
    }
    req->next_off = tid + 5 + position;
  } break;
  case BSON_TYPE_ARRAY:
  case BSON_TYPE_DOCUMENT: {
    uint32_t position;
    if (tid >= (proc - 4)) {
      req->err_off = tid;
      goto mark_invalid;
    }
    memcpy(&position, req->raw + req->d1, sizeof(position));
    position = BSON_UINT32_FROM_LE(position);
    if ((position > proc) || (position > (proc - tid))) {
      req->err_off = tid;
      goto mark_invalid;
    }
    req->next_off = tid + position;
  } break;
  case BSON_TYPE_OID:
    req->next_off = tid + 12;
    break;
  case BSON_TYPE_BOOL: {
    char inode;
    if (req->d1 >= proc) {
      req->err_off = tid;
      goto mark_invalid;
    }
    memcpy(&inode, req->raw + req->d1, 1);
    if (inode != 0x00 && inode != 0x01) {
      req->err_off = tid;
      goto mark_invalid;
    }
    req->next_off = tid + 1;
  } break;
  case BSON_TYPE_REGEX: {
    bool section = false;
    bool text = false;
    for (; tid < proc; tid++) {
      if (!rows[tid]) {
        req->d2 = ++tid;
        section = true;
        break;
      }
    }
    if (!section) {
      req->err_off = req->next_off;
      goto mark_invalid;
    }
    for (; tid < proc; tid++) {
      if (!rows[tid]) {
        text = true;
        break;
      }
    }
    if (!text) {
      req->err_off = req->next_off;
      goto mark_invalid;
    }
    req->next_off = tid + 1;
  } break;
  case BSON_TYPE_DBPOINTER: {
    uint32_t position;
    if (tid >= (proc - 4)) {
      req->err_off = tid;
      goto mark_invalid;
    }
    req->d2 = tid + 4;
    memcpy(&position, req->raw + req->d1, sizeof(position));
    position =
        BSON_UINT32_FROM_LE(position); /* Check valid string length. l counts
                                          '\0' but not 4 bytes for itself. */
    if (position == 0 || position > (proc - tid - 4)) {
      req->err_off = tid;
      goto mark_invalid;
    }
    if (*(req->raw + tid + position + 3)) { /* not null terminated */
      req->err_off = tid + position + 3;
      goto mark_invalid;
    }
    req->d3 = tid + 4 + position;
    req->next_off = tid + 4 + position + 12;
  } break;
  case BSON_TYPE_CODEWSCOPE: {
    uint32_t position;
    uint32_t rpx;
    if ((proc < 19) || (tid >= (proc - 14))) {
      req->err_off = tid;
      goto mark_invalid;
    }
    req->d2 = tid + 4;
    req->d3 = tid + 8;
    memcpy(&position, req->raw + req->d1, sizeof(position));
    position = BSON_UINT32_FROM_LE(position);
    if ((position < 14) || (position >= (proc - tid))) {
      req->err_off = tid;
      goto mark_invalid;
    }
    req->next_off = tid + position;
    if (req->next_off >= proc) {
      req->err_off = tid;
      goto mark_invalid;
    }
    memcpy(&position, req->raw + req->d2, sizeof(position));
    position = BSON_UINT32_FROM_LE(position);
    if (position == 0 || position >= (proc - tid - 4 - 4)) {
      req->err_off = tid;
      goto mark_invalid;
    }
    if ((tid + 4 + 4 + position + 4) >= req->next_off) {
      req->err_off = tid + 4;
      goto mark_invalid;
    }
    req->d4 = tid + 4 + 4 + position;
    memcpy(&rpx, req->raw + req->d4, sizeof(rpx));
    rpx = BSON_UINT32_FROM_LE(rpx);
    if ((tid + 4 + 4 + position + rpx) != req->next_off) {
      req->err_off = tid + 4 + 4 + position;
      goto mark_invalid;
    }
  } break;
  case BSON_TYPE_INT32:
    req->next_off = tid + 4;
    break;
  case BSON_TYPE_DECIMAL128:
    req->next_off = tid + 16;
    break;
  case BSON_TYPE_MAXKEY:
  case BSON_TYPE_MINKEY:
  case BSON_TYPE_NULL:
  case BSON_TYPE_UNDEFINED:
    req->next_off = tid;
    break;
  default:
    *scan = true; /* FALL THROUGH */
  case BSON_TYPE_EOD:
    req->err_off = tid;
    goto mark_invalid;
  } /*
     * Check to see if any of the field locations would overflow the
     * current BSON buffer. If so, set the error location to the offset
     * of where the field starts.
     */
  if (req->next_off >= proc) {
    req->err_off = tid;
    goto mark_invalid;
  }
  req->err_off = 0;
  return true;
mark_invalid:
  req->raw = NULL;
  req->proc = 0;
  req->next_off = 0;
  return false;
}