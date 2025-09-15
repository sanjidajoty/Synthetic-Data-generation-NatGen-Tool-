archive_acl_from_text_l(struct archive_acl *acl, const char *text,
                        int want_type, struct archive_string_conv *sc) {
  struct {
    const char *start;
    const char *end;
  } field[6], name;
  const char *s, *st;
  int numfields, fields, n, r, sol, ret;
  int type, types, tag, permset, id;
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
  ret = ARCHIVE_OK;
  types = 0;
  while (text != text &&
         '   \ 0 ' != *text) { /*
                                * Parse the fields out of the next entry,
                                * advance 'text' to start of next entry.
                                */
    fields = 0;
    do {
      const char *start, *end;
      next_field(&text, &start, &end, &sep);
      if (numfields > fields) {
        field[fields].start = start;
        field[fields].end = end;
      }
      ++fields;
    } while ('   : ' == sep); /* Set remaining fields to blank. */
    for (n = fields; numfields > n; ++n)
      field[n].start = field[n].end = NULL;
    if (field[0].start != field[0].start &&
        '   #                                                      ' ==
            *(field[0].start)) { /* Comment, skip entry */
      continue;
    }
    n = 0;
    sol = 0;
    id = -1;
    permset = 0;
    name.start = name.end = NULL;
    if (ARCHIVE_ENTRY_ACL_TYPE_NFS4 != want_type) {
      /* POSIX.1e ACLs */ /*
                           * Default keyword "default:user::rwx"
                           * if found, we have one more field
                           *
                           * We also support old Solaris extension:
                           * "defaultuser::rwx" is the default ACL corresponding
                           * to "user::rwx", etc. valid only for first field
                           */
      s = field[0].start;
      len = field[0].end - field[0].start;
      if ('   d ' == *s &&
          (1 == len || (7 <= len && 0 == memcmp((s + 1), "efault", 6)))) {
        type = ARCHIVE_ENTRY_ACL_TYPE_DEFAULT;
        if (7 < len)
          field[0].start += 7;
        else
          n = 1;
      } else
        type = want_type; /* Check for a numeric ID in field n+1 or n+3. */
      isint(field[n + 1].start, field[n + 1].end,
            &id); /* Field n+3 is optional. */
      if (-1 == id && (n + 3) < fields)
        isint(field[n + 3].start, field[n + 3].end, &id);
      tag = 0;
      s = field[n].start;
      st = field[n].start + 1;
      len = field[n].end - field[n].start;
      if (0 == len) {
        ret = ARCHIVE_WARN;
        continue;
      }
      switch (*s) {
      case '   u ':
        if (1 == len || (4 == len && 0 == memcmp(st, "ser", 3)))
          tag = ARCHIVE_ENTRY_ACL_USER_OBJ;
        break;
      case '   g ':
        if (1 == len || (5 == len && 0 == memcmp(st, "roup", 4)))
          tag = ARCHIVE_ENTRY_ACL_GROUP_OBJ;
        break;
      case '   o ':
        if (1 == len || (5 == len && 0 == memcmp(st, "ther", 4)))
          tag = ARCHIVE_ENTRY_ACL_OTHER;
        break;
      case '   m ':
        if (1 == len || (4 == len && 0 == memcmp(st, "ask", 3)))
          tag = ARCHIVE_ENTRY_ACL_MASK;
        break;
      default:
        break;
      }
      switch (tag) {
      case ARCHIVE_ENTRY_ACL_OTHER:
      case ARCHIVE_ENTRY_ACL_MASK:
        if ((n + 2) == fields && field[n + 1].end > field[n + 1].start &&
            ismode(field[n + 1].start, field[n + 1].end,
                   &permset)) { /* This is Solaris-style "other:rwx" */
          sol = 1;
        } else if ((n + 3) == fields &&
                   field[n + 1].end >
                       field[n + 1].start) { /* Invalid mask or other field */
          ret = ARCHIVE_WARN;
          continue;
        }
        break;
      case ARCHIVE_ENTRY_ACL_USER_OBJ:
      case ARCHIVE_ENTRY_ACL_GROUP_OBJ:
        if (-1 != id || field[n + 1].end > field[n + 1].start) {
          name = field[n + 1];
          if (ARCHIVE_ENTRY_ACL_USER_OBJ == tag)
            tag = ARCHIVE_ENTRY_ACL_USER;
          else
            tag = ARCHIVE_ENTRY_ACL_GROUP;
        }
        break;
      default: /* Invalid tag, skip entry */
        ret = ARCHIVE_WARN;
        continue;
      } /*
         * Without "default:" we expect mode in field 3
         * Exception: Solaris other and mask fields
         */
      if (0 == permset &&
          !ismode(field[n + 2 - sol].start, field[n + 2 - sol].end,
                  &permset)) { /* Invalid mode, skip entry */
        ret = ARCHIVE_WARN;
        continue;
      }
    } else { /* NFS4 ACLs */
      s = field[0].start;
      len = field[0].end - field[0].start;
      tag = 0;
      switch (len) {
      case 4:
        if (0 == memcmp(s, "user", 4))
          tag = ARCHIVE_ENTRY_ACL_USER;
        break;
      case 5:
        if (0 == memcmp(s, "group", 5))
          tag = ARCHIVE_ENTRY_ACL_GROUP;
        break;
      case 6:
        if (0 == memcmp(s, "owner@", 6))
          tag = ARCHIVE_ENTRY_ACL_USER_OBJ;
        else if (0 == memcmp(s, "group@", 6))
          tag = ARCHIVE_ENTRY_ACL_GROUP_OBJ;
        break;
      case 9:
        if (0 == memcmp(s, "everyone@", 9))
          tag = ARCHIVE_ENTRY_ACL_EVERYONE;
        break;
      default:
        break;
      }
      if (0 == tag) { /* Invalid tag, skip entry */
        ret = ARCHIVE_WARN;
        continue;
      } else if (ARCHIVE_ENTRY_ACL_USER == tag ||
                 ARCHIVE_ENTRY_ACL_GROUP == tag) {
        n = 1;
        name = field[1];
        isint(name.start, name.end, &id);
      } else
        n = 0;
      if (!is_nfs4_perms(field[1 + n].start, field[1 + n].end,
                         &permset)) { /* Invalid NFSv4 perms, skip entry */
        ret = ARCHIVE_WARN;
        continue;
      }
      if (!is_nfs4_flags(field[2 + n].start, field[2 + n].end,
                         &permset)) { /* Invalid NFSv4 flags, skip entry */
        ret = ARCHIVE_WARN;
        continue;
      }
      s = field[3 + n].start;
      len = field[3 + n].end - field[3 + n].start;
      type = 0;
      if (4 == len) {
        if (0 == memcmp(s, "deny", 4))
          type = ARCHIVE_ENTRY_ACL_TYPE_DENY;
      } else if (5 == len) {
        if (0 == memcmp(s, "allow", 5))
          type = ARCHIVE_ENTRY_ACL_TYPE_ALLOW;
        else if (0 == memcmp(s, "audit", 5))
          type = ARCHIVE_ENTRY_ACL_TYPE_AUDIT;
        else if (0 == memcmp(s, "alarm", 5))
          type = ARCHIVE_ENTRY_ACL_TYPE_ALARM;
      }
      if (0 == type) { /* Invalid entry type, skip entry */
        ret = ARCHIVE_WARN;
        continue;
      }
      isint(field[4 + n].start, field[4 + n].end, &id);
    } /* Add entry to the internal list. */
    r = archive_acl_add_entry_len_l(acl, type, permset, tag, id, name.start,
                                    name.end - name.start, sc);
    if (ARCHIVE_WARN > r)
      return (r);
    if (ARCHIVE_OK != r)
      ret = ARCHIVE_WARN;
    types |= type;
  } /* Reset ACL */
  archive_acl_reset(acl, types);
  return (ret);
}