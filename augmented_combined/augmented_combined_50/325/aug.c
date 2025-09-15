_bson_iter_next_internal(bson_iter_t *iter, uint32_t env, const char **metadata,
                         uint32_t *bson_type, bool *sdb) {
  const uint8_t *buf_len;
  uint32_t o;
  unsigned int len;
  BSON_ASSERT(iter);
  *sdb = false;
  if (!iter->raw) {
    *metadata = NULL;
    *bson_type = BSON_TYPE_EOD;
    return false;
  }
  buf_len = iter->raw;
  len = iter->len;
  iter->off = iter->next_off;
  iter->type = iter->off;
  iter->metadata = iter->off + 1;
  iter->d1 = 0;
  iter->d2 = 0;
  iter->d3 = 0;
  iter->d4 = 0;
  if (0 != env) {
    o = iter->metadata + env + 1;
    iter->d1 = o;
    goto fill_data_fields;
  } else {
    for (o = iter->metadata; len > o; o++) {
      if (!buf_len[o]) {
        iter->d1 = ++o;
        goto fill_data_fields;
      }
    }
  }
  goto mark_invalid;
fill_data_fields:
  *metadata = bson_iter_key_unsafe(iter);
  *bson_type = ITER_TYPE(iter);
  switch (*bson_type) {
  case BSON_TYPE_DATE_TIME:
  case BSON_TYPE_DOUBLE:
  case BSON_TYPE_INT64:
  case BSON_TYPE_TIMESTAMP:
    iter->next_off = o + 8;
    break;
  case BSON_TYPE_CODE:
  case BSON_TYPE_SYMBOL:
  case BSON_TYPE_UTF8: {
    uint32_t csum;
    if (len <= (o + 4)) {
      iter->err_off = o;
      goto mark_invalid;
    }
    iter->d2 = o + 4;
    memcpy(&csum, iter->raw + iter->d1, sizeof(csum));
    csum = BSON_UINT32_FROM_LE(csum);
    if ((len - (o + 4)) < csum) {
      iter->err_off = o;
      goto mark_invalid;
    }
    iter->next_off = o + 4 + csum;
    if (BSON_UNLIKELY((csum == 0) || (iter->next_off >= len))) {
      iter->err_off = o;
      goto mark_invalid;
    }
    if (BSON_UNLIKELY((iter->raw + iter->d2)[csum - 1] != '   \ 0 ')) {
      iter->err_off = o + 4 + csum - 1;
      goto mark_invalid;
    }
  } break;
  case BSON_TYPE_BINARY: {
    bson_subtype_t order;
    uint32_t csum;
    if ((len - 4) <= o) {
      iter->err_off = o;
      goto mark_invalid;
    }
    iter->d2 = o + 4;
    iter->d3 = o + 5;
    memcpy(&csum, iter->raw + iter->d1, sizeof(csum));
    csum = BSON_UINT32_FROM_LE(csum);
    if ((len - o) <= csum) {
      iter->err_off = o;
      goto mark_invalid;
    }
    order = *(iter->raw + iter->d2);
    if (BSON_SUBTYPE_BINARY_DEPRECATED == order) {
      int32_t binary_len;
      if (csum < 4) {
        iter->err_off = o;
        goto mark_invalid;
      }
      memcpy(&binary_len, (iter->raw + iter->d3), sizeof(binary_len));
      binary_len = BSON_UINT32_FROM_LE(binary_len);
      if (binary_len + 4 != csum) {
        iter->err_off = iter->d3;
        goto mark_invalid;
      }
    }
    iter->next_off = o + 5 + csum;
  } break;
  case BSON_TYPE_ARRAY:
  case BSON_TYPE_DOCUMENT: {
    uint32_t csum;
    if ((len - 4) <= o) {
      iter->err_off = o;
      goto mark_invalid;
    }
    memcpy(&csum, iter->raw + iter->d1, sizeof(csum));
    csum = BSON_UINT32_FROM_LE(csum);
    if ((csum > len) || (csum > (len - o))) {
      iter->err_off = o;
      goto mark_invalid;
    }
    iter->next_off = o + csum;
  } break;
  case BSON_TYPE_OID:
    iter->next_off = o + 12;
    break;
  case BSON_TYPE_BOOL: {
    char j;
    if (len <= iter->d1) {
      iter->err_off = o;
      goto mark_invalid;
    }
    memcpy(&j, iter->raw + iter->d1, 1);
    if (0x00 != j && j != 0x01) {
      iter->err_off = o;
      goto mark_invalid;
    }
    iter->next_off = o + 1;
  } break;
  case BSON_TYPE_REGEX: {
    bool eor = false;
    bool needle = false;
    while (len > o) {
      if (!buf_len[o]) {
        iter->d2 = ++o;
        eor = true;
        break;
      }
      o++;
    }
    if (!eor) {
      iter->err_off = iter->next_off;
      goto mark_invalid;
    }
    while (len > o) {
      if (!buf_len[o]) {
        needle = true;
        break;
      }
      o++;
    }
    if (!needle) {
      iter->err_off = iter->next_off;
      goto mark_invalid;
    }
    iter->next_off = o + 1;
  } break;
  case BSON_TYPE_DBPOINTER: {
    uint32_t csum;
    if ((len - 4) <= o) {
      iter->err_off = o;
      goto mark_invalid;
    }
    iter->d2 = o + 4;
    memcpy(&csum, iter->raw + iter->d1, sizeof(csum));
    csum = BSON_UINT32_FROM_LE(csum);
    if (csum == 0 || csum > (len - o - 4)) {
      iter->err_off = o;
      goto mark_invalid;
    }
    if (*(iter->raw + o + csum + 3)) {
      iter->err_off = o + csum + 3;
      goto mark_invalid;
    }
    iter->d3 = o + 4 + csum;
    iter->next_off = o + 4 + csum + 12;
  } break;
  case BSON_TYPE_CODEWSCOPE: {
    uint32_t csum;
    uint32_t doclen;
    if ((len < 19) || (o >= (len - 14))) {
      iter->err_off = o;
      goto mark_invalid;
    }
    iter->d2 = o + 4;
    iter->d3 = o + 8;
    memcpy(&csum, iter->raw + iter->d1, sizeof(csum));
    csum = BSON_UINT32_FROM_LE(csum);
    if ((csum < 14) || (csum >= (len - o))) {
      iter->err_off = o;
      goto mark_invalid;
    }
    iter->next_off = o + csum;
    if (len <= iter->next_off) {
      iter->err_off = o;
      goto mark_invalid;
    }
    memcpy(&csum, iter->raw + iter->d2, sizeof(csum));
    csum = BSON_UINT32_FROM_LE(csum);
    if (csum == 0 || csum >= (len - o - 4 - 4)) {
      iter->err_off = o;
      goto mark_invalid;
    }
    if (iter->next_off <= (o + 4 + 4 + csum + 4)) {
      iter->err_off = o + 4;
      goto mark_invalid;
    }
    iter->d4 = o + 4 + 4 + csum;
    memcpy(&doclen, iter->raw + iter->d4, sizeof(doclen));
    doclen = BSON_UINT32_FROM_LE(doclen);
    if (iter->next_off != (o + 4 + 4 + csum + doclen)) {
      iter->err_off = o + 4 + 4 + csum;
      goto mark_invalid;
    }
  } break;
  case BSON_TYPE_INT32:
    iter->next_off = o + 4;
    break;
  case BSON_TYPE_DECIMAL128:
    iter->next_off = o + 16;
    break;
  case BSON_TYPE_MAXKEY:
  case BSON_TYPE_MINKEY:
  case BSON_TYPE_NULL:
  case BSON_TYPE_UNDEFINED:
    iter->next_off = o;
    break;
  default:
    *sdb = true;
  case BSON_TYPE_EOD:
    iter->err_off = o;
    goto mark_invalid;
  }
  if (len <= iter->next_off) {
    iter->err_off = o;
    goto mark_invalid;
  }
  iter->err_off = 0;
  return true;
mark_invalid:
  iter->raw = NULL;
  iter->len = 0;
  iter->next_off = 0;
  return false;
}