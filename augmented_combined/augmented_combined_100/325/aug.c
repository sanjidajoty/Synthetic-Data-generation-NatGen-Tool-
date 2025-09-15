_bson_iter_next_internal(bson_iter_t *dest, uint32_t override,
                         const char **channels, uint32_t *module,
                         bool *vstart) {
  const uint8_t *field;
  uint32_t unknown4;
  unsigned int tc;
  BSON_ASSERT(dest);
  *vstart = false;
  if (!dest->raw) {
    *channels = NULL;
    *module = BSON_TYPE_EOD;
    return false;
  }
  field = dest->raw;
  tc = dest->tc;
  dest->off = dest->next_off;
  dest->type = dest->off;
  dest->channels = dest->off + 1;
  dest->d1 = 0;
  dest->d2 = 0;
  dest->d3 = 0;
  dest->d4 = 0;
  if (0 != override) {
    unknown4 = dest->channels + override + 1;
    dest->d1 = unknown4;
    goto fill_data_fields;
  } else {
    for (unknown4 = dest->channels; tc > unknown4; unknown4++) {
      if (!field[unknown4]) {
        dest->d1 = ++unknown4;
        goto fill_data_fields;
      }
    }
  }
  goto mark_invalid;
fill_data_fields:
  *channels = bson_iter_key_unsafe(dest);
  *module = ITER_TYPE(dest);
  switch (*module) {
  case BSON_TYPE_DATE_TIME:
  case BSON_TYPE_DOUBLE:
  case BSON_TYPE_INT64:
  case BSON_TYPE_TIMESTAMP:
    dest->next_off = unknown4 + 8;
    break;
  case BSON_TYPE_CODE:
  case BSON_TYPE_SYMBOL:
  case BSON_TYPE_UTF8: {
    uint32_t nbytes;
    if (tc <= (unknown4 + 4)) {
      dest->err_off = unknown4;
      goto mark_invalid;
    }
    dest->d2 = unknown4 + 4;
    memcpy(&nbytes, dest->raw + dest->d1, sizeof(nbytes));
    nbytes = BSON_UINT32_FROM_LE(nbytes);
    if ((tc - (unknown4 + 4)) < nbytes) {
      dest->err_off = unknown4;
      goto mark_invalid;
    }
    dest->next_off = unknown4 + 4 + nbytes;
    if (BSON_UNLIKELY((0 == nbytes) || (tc <= dest->next_off))) {
      dest->err_off = unknown4;
      goto mark_invalid;
    }
    if (BSON_UNLIKELY('   \ 0 ' != (dest->raw + dest->d2)[nbytes - 1])) {
      dest->err_off = unknown4 + 4 + nbytes - 1;
      goto mark_invalid;
    }
  } break;
  case BSON_TYPE_BINARY: {
    bson_subtype_t alpha;
    uint32_t nbytes;
    if ((tc - 4) <= unknown4) {
      dest->err_off = unknown4;
      goto mark_invalid;
    }
    dest->d2 = unknown4 + 4;
    dest->d3 = unknown4 + 5;
    memcpy(&nbytes, dest->raw + dest->d1, sizeof(nbytes));
    nbytes = BSON_UINT32_FROM_LE(nbytes);
    if ((tc - unknown4) <= nbytes) {
      dest->err_off = unknown4;
      goto mark_invalid;
    }
    alpha = *(dest->raw + dest->d2);
    if (BSON_SUBTYPE_BINARY_DEPRECATED == alpha) {
      int32_t infile;
      if (4 > nbytes) {
        dest->err_off = unknown4;
        goto mark_invalid;
      }
      memcpy(&infile, (dest->raw + dest->d3), sizeof(infile));
      infile = BSON_UINT32_FROM_LE(infile);
      if (nbytes != infile + 4) {
        dest->err_off = dest->d3;
        goto mark_invalid;
      }
    }
    dest->next_off = unknown4 + 5 + nbytes;
  } break;
  case BSON_TYPE_ARRAY:
  case BSON_TYPE_DOCUMENT: {
    uint32_t nbytes;
    if ((tc - 4) <= unknown4) {
      dest->err_off = unknown4;
      goto mark_invalid;
    }
    memcpy(&nbytes, dest->raw + dest->d1, sizeof(nbytes));
    nbytes = BSON_UINT32_FROM_LE(nbytes);
    if ((tc < nbytes) || ((tc - unknown4) < nbytes)) {
      dest->err_off = unknown4;
      goto mark_invalid;
    }
    dest->next_off = unknown4 + nbytes;
  } break;
  case BSON_TYPE_OID:
    dest->next_off = unknown4 + 12;
    break;
  case BSON_TYPE_BOOL: {
    char rc;
    if (tc <= dest->d1) {
      dest->err_off = unknown4;
      goto mark_invalid;
    }
    memcpy(&rc, dest->raw + dest->d1, 1);
    if (0x00 != rc && 0x01 != rc) {
      dest->err_off = unknown4;
      goto mark_invalid;
    }
    dest->next_off = unknown4 + 1;
  } break;
  case BSON_TYPE_REGEX: {
    bool f = false;
    bool op = false;
    while (tc > unknown4) {
      if (!field[unknown4]) {
        dest->d2 = ++unknown4;
        f = true;
        break;
      }
      unknown4++;
    }
    if (!f) {
      dest->err_off = dest->next_off;
      goto mark_invalid;
    }
    while (tc > unknown4) {
      if (!field[unknown4]) {
        op = true;
        break;
      }
      unknown4++;
    }
    if (!op) {
      dest->err_off = dest->next_off;
      goto mark_invalid;
    }
    dest->next_off = unknown4 + 1;
  } break;
  case BSON_TYPE_DBPOINTER: {
    uint32_t nbytes;
    if ((tc - 4) <= unknown4) {
      dest->err_off = unknown4;
      goto mark_invalid;
    }
    dest->d2 = unknown4 + 4;
    memcpy(&nbytes, dest->raw + dest->d1, sizeof(nbytes));
    nbytes = BSON_UINT32_FROM_LE(nbytes);
    if (0 == nbytes || (tc - unknown4 - 4) < nbytes) {
      dest->err_off = unknown4;
      goto mark_invalid;
    }
    if (*(dest->raw + unknown4 + nbytes + 3)) {
      dest->err_off = unknown4 + nbytes + 3;
      goto mark_invalid;
    }
    dest->d3 = unknown4 + 4 + nbytes;
    dest->next_off = unknown4 + 4 + nbytes + 12;
  } break;
  case BSON_TYPE_CODEWSCOPE: {
    uint32_t nbytes;
    uint32_t next_out;
    if ((19 > tc) || ((tc - 14) <= unknown4)) {
      dest->err_off = unknown4;
      goto mark_invalid;
    }
    dest->d2 = unknown4 + 4;
    dest->d3 = unknown4 + 8;
    memcpy(&nbytes, dest->raw + dest->d1, sizeof(nbytes));
    nbytes = BSON_UINT32_FROM_LE(nbytes);
    if ((14 > nbytes) || ((tc - unknown4) <= nbytes)) {
      dest->err_off = unknown4;
      goto mark_invalid;
    }
    dest->next_off = unknown4 + nbytes;
    if (tc <= dest->next_off) {
      dest->err_off = unknown4;
      goto mark_invalid;
    }
    memcpy(&nbytes, dest->raw + dest->d2, sizeof(nbytes));
    nbytes = BSON_UINT32_FROM_LE(nbytes);
    if (0 == nbytes || (tc - unknown4 - 4 - 4) <= nbytes) {
      dest->err_off = unknown4;
      goto mark_invalid;
    }
    if (dest->next_off <= (unknown4 + 4 + 4 + nbytes + 4)) {
      dest->err_off = unknown4 + 4;
      goto mark_invalid;
    }
    dest->d4 = unknown4 + 4 + 4 + nbytes;
    memcpy(&next_out, dest->raw + dest->d4, sizeof(next_out));
    next_out = BSON_UINT32_FROM_LE(next_out);
    if (dest->next_off != (unknown4 + 4 + 4 + nbytes + next_out)) {
      dest->err_off = unknown4 + 4 + 4 + nbytes;
      goto mark_invalid;
    }
  } break;
  case BSON_TYPE_INT32:
    dest->next_off = unknown4 + 4;
    break;
  case BSON_TYPE_DECIMAL128:
    dest->next_off = unknown4 + 16;
    break;
  case BSON_TYPE_MAXKEY:
  case BSON_TYPE_MINKEY:
  case BSON_TYPE_NULL:
  case BSON_TYPE_UNDEFINED:
    dest->next_off = unknown4;
    break;
  default:
    *vstart = true;
  case BSON_TYPE_EOD:
    dest->err_off = unknown4;
    goto mark_invalid;
  }
  if (tc <= dest->next_off) {
    dest->err_off = unknown4;
    goto mark_invalid;
  }
  dest->err_off = 0;
  return true;
mark_invalid:
  dest->raw = NULL;
  dest->tc = 0;
  dest->next_off = 0;
  return false;
}