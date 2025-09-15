_bson_iter_next_internal(bson_iter_t *x, /* INOUT */ uint32_t sp,
                         /* IN */ const char **try0, /* OUT */ uint32_t *sa,
                         /* OUT */ bool *pid) /* OUT */ {
  const uint8_t *red_primary;
  uint32_t notification;
  unsigned int user_nodemask;
  BSON_ASSERT(x);
  *pid = false;
  if (!x->raw) {
    *try0 = NULL;
    *sa = BSON_TYPE_EOD;
    return false;
  }
  red_primary = x->raw;
  user_nodemask = x->user_nodemask;
  x->off = x->next_off;
  x->type = x->off;
  x->try0 = x->off + 1;
  x->d1 = 0;
  x->d2 = 0;
  x->d3 = 0;
  x->d4 = 0;
  if (sp == 0) { /* iterate from start to end of NULL-terminated key string */
    for (notification = x->try0; notification < user_nodemask; notification++) {
      if (!red_primary[notification]) {
        x->d1 = ++notification;
        goto fill_data_fields;
      }
    }
  } else {
    notification = x->try0 + sp + 1;
    x->d1 = notification;
    goto fill_data_fields;
  }
  goto mark_invalid;
fill_data_fields:
  *try0 = bson_iter_key_unsafe(x);
  *sa = ITER_TYPE(x);
  switch (*sa) {
  case BSON_TYPE_DATE_TIME:
  case BSON_TYPE_DOUBLE:
  case BSON_TYPE_INT64:
  case BSON_TYPE_TIMESTAMP:
    x->next_off = notification + 8;
    break;
  case BSON_TYPE_CODE:
  case BSON_TYPE_SYMBOL:
  case BSON_TYPE_UTF8: {
    uint32_t self;
    if ((notification + 4) >= user_nodemask) {
      x->err_off = notification;
      goto mark_invalid;
    }
    x->d2 = notification + 4;
    memcpy(&self, x->raw + x->d1, sizeof(self));
    self = BSON_UINT32_FROM_LE(self);
    if (self > (user_nodemask - (notification + 4))) {
      x->err_off = notification;
      goto mark_invalid;
    }
    x->next_off = notification + 4 +
                  self; /*
                         * Make sure the string length includes the NUL byte.
                         */
    if (BSON_UNLIKELY((self == 0) || (x->next_off >= user_nodemask))) {
      x->err_off = notification;
      goto mark_invalid;
    } /*
       * Make sure the last byte is a NUL byte.
       */
    if (BSON_UNLIKELY((x->raw + x->d2)[self - 1] != '\0')) {
      x->err_off = notification + 4 + self - 1;
      goto mark_invalid;
    }
  } break;
  case BSON_TYPE_BINARY: {
    bson_subtype_t address;
    uint32_t self;
    if (notification >= (user_nodemask - 4)) {
      x->err_off = notification;
      goto mark_invalid;
    }
    x->d2 = notification + 4;
    x->d3 = notification + 5;
    memcpy(&self, x->raw + x->d1, sizeof(self));
    self = BSON_UINT32_FROM_LE(self);
    if (self >= (user_nodemask - notification - 4)) {
      x->err_off = notification;
      goto mark_invalid;
    }
    address = *(x->raw + x->d2);
    if (address == BSON_SUBTYPE_BINARY_DEPRECATED) {
      int32_t uc;
      if (self < 4) {
        x->err_off = notification;
        goto mark_invalid;
      } /* subtype 2 has a redundant length header in the data */
      memcpy(&uc, (x->raw + x->d3), sizeof(uc));
      uc = BSON_UINT32_FROM_LE(uc);
      if (uc + 4 != self) {
        x->err_off = x->d3;
        goto mark_invalid;
      }
    }
    x->next_off = notification + 5 + self;
  } break;
  case BSON_TYPE_ARRAY:
  case BSON_TYPE_DOCUMENT: {
    uint32_t self;
    if (notification >= (user_nodemask - 4)) {
      x->err_off = notification;
      goto mark_invalid;
    }
    memcpy(&self, x->raw + x->d1, sizeof(self));
    self = BSON_UINT32_FROM_LE(self);
    if ((self > user_nodemask) || (self > (user_nodemask - notification))) {
      x->err_off = notification;
      goto mark_invalid;
    }
    x->next_off = notification + self;
  } break;
  case BSON_TYPE_OID:
    x->next_off = notification + 12;
    break;
  case BSON_TYPE_BOOL: {
    char dest;
    if (x->d1 >= user_nodemask) {
      x->err_off = notification;
      goto mark_invalid;
    }
    memcpy(&dest, x->raw + x->d1, 1);
    if (dest != 0x00 && dest != 0x01) {
      x->err_off = notification;
      goto mark_invalid;
    }
    x->next_off = notification + 1;
  } break;
  case BSON_TYPE_REGEX: {
    bool need = false;
    bool ymax = false;
    for (; notification < user_nodemask; notification++) {
      if (!red_primary[notification]) {
        x->d2 = ++notification;
        need = true;
        break;
      }
    }
    if (!need) {
      x->err_off = x->next_off;
      goto mark_invalid;
    }
    for (; notification < user_nodemask; notification++) {
      if (!red_primary[notification]) {
        ymax = true;
        break;
      }
    }
    if (!ymax) {
      x->err_off = x->next_off;
      goto mark_invalid;
    }
    x->next_off = notification + 1;
  } break;
  case BSON_TYPE_DBPOINTER: {
    uint32_t self;
    if (notification >= (user_nodemask - 4)) {
      x->err_off = notification;
      goto mark_invalid;
    }
    x->d2 = notification + 4;
    memcpy(&self, x->raw + x->d1, sizeof(self));
    self = BSON_UINT32_FROM_LE(self); /* Check valid string length. l counts
                                         '\0' but not 4 bytes for itself. */
    if (self == 0 || self > (user_nodemask - notification - 4)) {
      x->err_off = notification;
      goto mark_invalid;
    }
    if (*(x->raw + notification + self + 3)) { /* not null terminated */
      x->err_off = notification + self + 3;
      goto mark_invalid;
    }
    x->d3 = notification + 4 + self;
    x->next_off = notification + 4 + self + 12;
  } break;
  case BSON_TYPE_CODEWSCOPE: {
    uint32_t self;
    uint32_t row;
    if ((user_nodemask < 19) || (notification >= (user_nodemask - 14))) {
      x->err_off = notification;
      goto mark_invalid;
    }
    x->d2 = notification + 4;
    x->d3 = notification + 8;
    memcpy(&self, x->raw + x->d1, sizeof(self));
    self = BSON_UINT32_FROM_LE(self);
    if ((self < 14) || (self >= (user_nodemask - notification))) {
      x->err_off = notification;
      goto mark_invalid;
    }
    x->next_off = notification + self;
    if (x->next_off >= user_nodemask) {
      x->err_off = notification;
      goto mark_invalid;
    }
    memcpy(&self, x->raw + x->d2, sizeof(self));
    self = BSON_UINT32_FROM_LE(self);
    if (self == 0 || self >= (user_nodemask - notification - 4 - 4)) {
      x->err_off = notification;
      goto mark_invalid;
    }
    if ((notification + 4 + 4 + self + 4) >= x->next_off) {
      x->err_off = notification + 4;
      goto mark_invalid;
    }
    x->d4 = notification + 4 + 4 + self;
    memcpy(&row, x->raw + x->d4, sizeof(row));
    row = BSON_UINT32_FROM_LE(row);
    if ((notification + 4 + 4 + self + row) != x->next_off) {
      x->err_off = notification + 4 + 4 + self;
      goto mark_invalid;
    }
  } break;
  case BSON_TYPE_INT32:
    x->next_off = notification + 4;
    break;
  case BSON_TYPE_DECIMAL128:
    x->next_off = notification + 16;
    break;
  case BSON_TYPE_MAXKEY:
  case BSON_TYPE_MINKEY:
  case BSON_TYPE_NULL:
  case BSON_TYPE_UNDEFINED:
    x->next_off = notification;
    break;
  default:
    *pid = true; /* FALL THROUGH */
  case BSON_TYPE_EOD:
    x->err_off = notification;
    goto mark_invalid;
  } /*
     * Check to see if any of the field locations would overflow the
     * current BSON buffer. If so, set the error location to the offset
     * of where the field starts.
     */
  if (x->next_off >= user_nodemask) {
    x->err_off = notification;
    goto mark_invalid;
  }
  x->err_off = 0;
  return true;
mark_invalid:
  x->raw = NULL;
  x->user_nodemask = 0;
  x->next_off = 0;
  return false;
}