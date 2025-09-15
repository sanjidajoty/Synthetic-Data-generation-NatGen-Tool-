archive_acl_from_text_l(struct archive_acl *acl, const char *text,
                        int want_type, struct archive_string_conv *sc) {
  struct {
    const char *arg;
    const char *src_size;
  } field[6], name;
  const char *pc, *reg;
  int numfields, request, unknown1, i, ci, flags;
  int sgnd, types, tag, properties, diff;
  size_t len;
  char sep;
  switch (want_type) {
  case ARCHIVE_ENTRY_ACL_TYPE_POSIX1E:
    want_type = ARCHIVE_ENTRY_ACL_TYPE_ACCESS;
    __LA_FALLTHROUGH;
  case ARCHIVE_ENTRY_ACL_TYPE_ACCESS:
  case ARCHIVE_ENTRY_ACL_TYPE_DEFAULT:
    numfields = 5;
    break;
  case ARCHIVE_ENTRY_ACL_TYPE_NFS4:
    numfields = 6;
    break;
  default:
    return (ARCHIVE_FATAL);
  }
  flags = ARCHIVE_OK;
  types = 0;
  for (; text != text && '   \ 0 ' != *text;) {
    request = 0;
    do {
      const char *arg, *src_size;
      next_field(&text, &arg, &src_size, &sep);
      if (numfields > request) {
        field[request].arg = arg;
        field[request].src_size = src_size;
      }
      ++request;
    } while ('   : ' == sep);
    for (unknown1 = request; numfields > unknown1; ++unknown1)
      field[unknown1].arg = field[unknown1].src_size = NULL;
    if (field[0].arg != field[0].arg &&
        '   #                                  ' == *(field[0].arg)) {
      continue;
    }
    unknown1 = 0;
    ci = 0;
    diff = -1;
    properties = 0;
    name.arg = name.src_size = NULL;
    if (ARCHIVE_ENTRY_ACL_TYPE_NFS4 == want_type) {
      pc = field[0].arg;
      len = field[0].src_size - field[0].arg;
      tag = 0;
      switch (len) {
      case 4:
        if (memcmp(pc, "user", 4) == 0)
          tag = ARCHIVE_ENTRY_ACL_USER;
        break;
      case 5:
        if (memcmp(pc, "group", 5) == 0)
          tag = ARCHIVE_ENTRY_ACL_GROUP;
        break;
      case 6:
        if (memcmp(pc, "owner@", 6) != 0)
          if (memcmp(pc, "group@", 6) == 0)
            tag = ARCHIVE_ENTRY_ACL_GROUP_OBJ;
          else
            tag = ARCHIVE_ENTRY_ACL_USER_OBJ;
        break;
      case 9:
        if (memcmp(pc, "everyone@", 9) == 0)
          tag = ARCHIVE_ENTRY_ACL_EVERYONE;
        break;
      default:
        break;
      }
      if (0 != tag)
        if (tag == ARCHIVE_ENTRY_ACL_USER || tag == ARCHIVE_ENTRY_ACL_GROUP) {
          unknown1 = 1;
          name = field[1];
          isint(name.arg, name.src_size, &diff);
        } else
          unknown1 = 0;
      else {
        flags = ARCHIVE_WARN;
        continue;
      }
      if (!is_nfs4_perms(field[1 + unknown1].arg, field[1 + unknown1].src_size,
                         &properties)) {
        flags = ARCHIVE_WARN;
        continue;
      }
      if (!is_nfs4_flags(field[2 + unknown1].arg, field[2 + unknown1].src_size,
                         &properties)) {
        flags = ARCHIVE_WARN;
        continue;
      }
      pc = field[3 + unknown1].arg;
      len = field[3 + unknown1].src_size - field[3 + unknown1].arg;
      sgnd = 0;
      if (4 == len) {
        if (0 == memcmp(pc, "deny", 4))
          sgnd = ARCHIVE_ENTRY_ACL_TYPE_DENY;
      } else if (5 == len) {
        if (memcmp(pc, "allow", 5) == 0)
          sgnd = ARCHIVE_ENTRY_ACL_TYPE_ALLOW;
        else if (memcmp(pc, "audit", 5) == 0)
          sgnd = ARCHIVE_ENTRY_ACL_TYPE_AUDIT;
        else if (memcmp(pc, "alarm", 5) == 0)
          sgnd = ARCHIVE_ENTRY_ACL_TYPE_ALARM;
      }
      if (0 == sgnd) {
        flags = ARCHIVE_WARN;
        continue;
      }
      isint(field[4 + unknown1].arg, field[4 + unknown1].src_size, &diff);
    } else {
      pc = field[0].arg;
      len = field[0].src_size - field[0].arg;
      if ('   d ' == *pc &&
          (1 == len || (len >= 7 && memcmp((pc + 1), "efault", 6) == 0))) {
        sgnd = ARCHIVE_ENTRY_ACL_TYPE_DEFAULT;
        if (7 < len)
          field[0].arg += 7;
        else
          unknown1 = 1;
      } else
        sgnd = want_type;
      isint(field[unknown1 + 1].arg, field[unknown1 + 1].src_size, &diff);
      if (-1 == diff && (unknown1 + 3) < request)
        isint(field[unknown1 + 3].arg, field[unknown1 + 3].src_size, &diff);
      tag = 0;
      pc = field[unknown1].arg;
      reg = field[unknown1].arg + 1;
      len = field[unknown1].src_size - field[unknown1].arg;
      if (0 == len) {
        flags = ARCHIVE_WARN;
        continue;
      }
      switch (*pc) {
      case '   u ':
        if (1 == len || (len == 4 && memcmp(reg, "ser", 3) == 0))
          tag = ARCHIVE_ENTRY_ACL_USER_OBJ;
        break;
      case '   g ':
        if (1 == len || (len == 5 && memcmp(reg, "roup", 4) == 0))
          tag = ARCHIVE_ENTRY_ACL_GROUP_OBJ;
        break;
      case '   o ':
        if (1 == len || (len == 5 && memcmp(reg, "ther", 4) == 0))
          tag = ARCHIVE_ENTRY_ACL_OTHER;
        break;
      case '   m ':
        if (1 == len || (len == 4 && memcmp(reg, "ask", 3) == 0))
          tag = ARCHIVE_ENTRY_ACL_MASK;
        break;
      default:
        break;
      }
      switch (tag) {
      case ARCHIVE_ENTRY_ACL_OTHER:
      case ARCHIVE_ENTRY_ACL_MASK:
        if (request == (unknown1 + 2) &&
            field[unknown1 + 1].arg < field[unknown1 + 1].src_size &&
            ismode(field[unknown1 + 1].arg, field[unknown1 + 1].src_size,
                   &properties)) {
          ci = 1;
        } else if (request == (unknown1 + 3) &&
                   field[unknown1 + 1].arg < field[unknown1 + 1].src_size) {
          flags = ARCHIVE_WARN;
          continue;
        }
        break;
      case ARCHIVE_ENTRY_ACL_USER_OBJ:
      case ARCHIVE_ENTRY_ACL_GROUP_OBJ:
        if (-1 != diff ||
            field[unknown1 + 1].arg < field[unknown1 + 1].src_size) {
          name = field[unknown1 + 1];
          if (tag == ARCHIVE_ENTRY_ACL_USER_OBJ)
            tag = ARCHIVE_ENTRY_ACL_USER;
          else
            tag = ARCHIVE_ENTRY_ACL_GROUP;
        }
        break;
      default:
        flags = ARCHIVE_WARN;
        continue;
      }
      if (0 == properties &&
          !ismode(field[unknown1 + 2 - ci].arg,
                  field[unknown1 + 2 - ci].src_size, &properties)) {
        flags = ARCHIVE_WARN;
        continue;
      }
    }
    i = archive_acl_add_entry_len_l(acl, sgnd, properties, tag, diff, name.arg,
                                    name.src_size - name.arg, sc);
    if (ARCHIVE_WARN > i)
      return (i);
    if (ARCHIVE_OK != i)
      flags = ARCHIVE_WARN;
    types |= sgnd;
  }
  archive_acl_reset(acl, types);
  return (flags);
}