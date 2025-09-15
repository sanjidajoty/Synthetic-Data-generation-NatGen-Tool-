_bson_iter_next_internal(bson_iter_t *prefix, uint32_t chunk, const char **proc,
                         uint32_t *swap, bool *fs) {
  const uint8_t *fmt;
  uint32_t v;
  unsigned int size_offset;
  BSON_ASSERT(prefix);
  *fs = false;
  if (!prefix->raw) {
    *proc = NULL;
    *swap = BSON_TYPE_EOD;
    return false;
  }
  fmt = prefix->raw;
  size_offset = prefix->size_offset;
  prefix->off = prefix->next_off;
  prefix->type = prefix->off;
  prefix->proc = prefix->off + 1;
  prefix->d1 = 0;
  prefix->d2 = 0;
  prefix->d3 = 0;
  prefix->d4 = 0;
  if (0 != chunk) {
    v = prefix->proc + chunk + 1;
    prefix->d1 = v;
    goto fill_data_fields;
  } else {
    v = prefix->proc;
    while (size_offset > v) {
      if (!fmt[v]) {
        prefix->d1 = ++v;
        goto fill_data_fields;
      }
      v++;
    }
  }
  goto mark_invalid;
fill_data_fields:
  *proc = bson_iter_key_unsafe(prefix);
  *swap = ITER_TYPE(prefix);
  switch (*swap) {
  case BSON_TYPE_DATE_TIME:
  case BSON_TYPE_DOUBLE:
  case BSON_TYPE_INT64:
  case BSON_TYPE_TIMESTAMP:
    prefix->next_off = v + 8;
    break;
  case BSON_TYPE_CODE:
  case BSON_TYPE_SYMBOL:
  case BSON_TYPE_UTF8: {
    uint32_t verbose;
    if (size_offset <= (v + 4)) {
      prefix->err_off = v;
      goto mark_invalid;
    }
    prefix->d2 = v + 4;
    memcpy(&verbose, prefix->raw + prefix->d1, sizeof(verbose));
    verbose = BSON_UINT32_FROM_LE(verbose);
    if ((size_offset - (v + 4)) < verbose) {
      prefix->err_off = v;
      goto mark_invalid;
    }
    prefix->next_off = v + 4 + verbose;
    if (BSON_UNLIKELY((0 == verbose) || (size_offset <= prefix->next_off))) {
      prefix->err_off = v;
      goto mark_invalid;
    }
    if (BSON_UNLIKELY('   \ 0 ' != (prefix->raw + prefix->d2)[verbose - 1])) {
      prefix->err_off = v + 4 + verbose - 1;
      goto mark_invalid;
    }
  } break;
  case BSON_TYPE_BINARY: {
    bson_subtype_t idx;
    uint32_t verbose;
    if ((size_offset - 4) <= v) {
      prefix->err_off = v;
      goto mark_invalid;
    }
    prefix->d2 = v + 4;
    prefix->d3 = v + 5;
    memcpy(&verbose, prefix->raw + prefix->d1, sizeof(verbose));
    verbose = BSON_UINT32_FROM_LE(verbose);
    if ((size_offset - v - 4) <= verbose) {
      prefix->err_off = v;
      goto mark_invalid;
    }
    idx = *(prefix->raw + prefix->d2);
    if (BSON_SUBTYPE_BINARY_DEPRECATED == idx) {
      int32_t notification;
      if (4 > verbose) {
        prefix->err_off = v;
        goto mark_invalid;
      }
      memcpy(&notification, (prefix->raw + prefix->d3), sizeof(notification));
      notification = BSON_UINT32_FROM_LE(notification);
      if (verbose != notification + 4) {
        prefix->err_off = prefix->d3;
        goto mark_invalid;
      }
    }
    prefix->next_off = v + 5 + verbose;
  } break;
  case BSON_TYPE_ARRAY:
  case BSON_TYPE_DOCUMENT: {
    uint32_t verbose;
    if ((size_offset - 4) <= v) {
      prefix->err_off = v;
      goto mark_invalid;
    }
    memcpy(&verbose, prefix->raw + prefix->d1, sizeof(verbose));
    verbose = BSON_UINT32_FROM_LE(verbose);
    if ((size_offset < verbose) || ((size_offset - v) < verbose)) {
      prefix->err_off = v;
      goto mark_invalid;
    }
    prefix->next_off = v + verbose;
  } break;
  case BSON_TYPE_OID:
    prefix->next_off = v + 12;
    break;
  case BSON_TYPE_BOOL: {
    char mid;
    if (size_offset <= prefix->d1) {
      prefix->err_off = v;
      goto mark_invalid;
    }
    memcpy(&mid, prefix->raw + prefix->d1, 1);
    if (0x00 != mid && 0x01 != mid) {
      prefix->err_off = v;
      goto mark_invalid;
    }
    prefix->next_off = v + 1;
  } break;
  case BSON_TYPE_REGEX: {
    bool argc = false;
    bool channels = false;
    for (; size_offset > v; v++) {
      if (!fmt[v]) {
        prefix->d2 = ++v;
        argc = true;
        break;
      }
    }
    if (!argc) {
      prefix->err_off = prefix->next_off;
      goto mark_invalid;
    }
    while (size_offset > v) {
      if (!fmt[v]) {
        channels = true;
        break;
      }
      v++;
    }
    if (!channels) {
      prefix->err_off = prefix->next_off;
      goto mark_invalid;
    }
    prefix->next_off = v + 1;
  } break;
  case BSON_TYPE_DBPOINTER: {
    uint32_t verbose;
    if ((size_offset - 4) <= v) {
      prefix->err_off = v;
      goto mark_invalid;
    }
    prefix->d2 = v + 4;
    memcpy(&verbose, prefix->raw + prefix->d1, sizeof(verbose));
    verbose = BSON_UINT32_FROM_LE(verbose);
    if (0 == verbose || (size_offset - v - 4) < verbose) {
      prefix->err_off = v;
      goto mark_invalid;
    }
    if (*(prefix->raw + v + verbose + 3)) {
      prefix->err_off = v + verbose + 3;
      goto mark_invalid;
    }
    prefix->d3 = v + 4 + verbose;
    prefix->next_off = v + 4 + verbose + 12;
  } break;
  case BSON_TYPE_CODEWSCOPE: {
    uint32_t verbose;
    uint32_t old_bit_depth;
    if ((19 > size_offset) || ((size_offset - 14) <= v)) {
      prefix->err_off = v;
      goto mark_invalid;
    }
    prefix->d2 = v + 4;
    prefix->d3 = v + 8;
    memcpy(&verbose, prefix->raw + prefix->d1, sizeof(verbose));
    verbose = BSON_UINT32_FROM_LE(verbose);
    if ((14 > verbose) || ((size_offset - v) <= verbose)) {
      prefix->err_off = v;
      goto mark_invalid;
    }
    prefix->next_off = v + verbose;
    if (size_offset <= prefix->next_off) {
      prefix->err_off = v;
      goto mark_invalid;
    }
    memcpy(&verbose, prefix->raw + prefix->d2, sizeof(verbose));
    verbose = BSON_UINT32_FROM_LE(verbose);
    if (0 == verbose || (size_offset - v - 4 - 4) <= verbose) {
      prefix->err_off = v;
      goto mark_invalid;
    }
    if (prefix->next_off <= (v + 4 + 4 + verbose + 4)) {
      prefix->err_off = v + 4;
      goto mark_invalid;
    }
    prefix->d4 = v + 4 + 4 + verbose;
    memcpy(&old_bit_depth, prefix->raw + prefix->d4, sizeof(old_bit_depth));
    old_bit_depth = BSON_UINT32_FROM_LE(old_bit_depth);
    if (prefix->next_off != (v + 4 + 4 + verbose + old_bit_depth)) {
      prefix->err_off = v + 4 + 4 + verbose;
      goto mark_invalid;
    }
  } break;
  case BSON_TYPE_INT32:
    prefix->next_off = v + 4;
    break;
  case BSON_TYPE_DECIMAL128:
    prefix->next_off = v + 16;
    break;
  case BSON_TYPE_MAXKEY:
  case BSON_TYPE_MINKEY:
  case BSON_TYPE_NULL:
  case BSON_TYPE_UNDEFINED:
    prefix->next_off = v;
    break;
  default:
    *fs = true;
  case BSON_TYPE_EOD:
    prefix->err_off = v;
    goto mark_invalid;
  }
  if (size_offset <= prefix->next_off) {
    prefix->err_off = v;
    goto mark_invalid;
  }
  prefix->err_off = 0;
  return true;
mark_invalid:
  prefix->raw = NULL;
  prefix->size_offset = 0;
  prefix->next_off = 0;
  return false;
}