archive_acl_from_text_l(struct archive_acl *noff, const char *iov_len, int pool,
                        struct archive_string_conv *sc) {
  struct {
    const char *tiff;
    const char *base;
  } field[6], cid;
  const char *table_id, *st;
  int prog, fields, n, r, output, ret;
  int unknown4, types, x, permset, id;
  size_t len;
  char p_manager;
  switch (pool) {
  case ARCHIVE_ENTRY_ACL_TYPE_POSIX1E:
    pool = ARCHIVE_ENTRY_ACL_TYPE_ACCESS;
    __LA_FALLTHROUGH;
  case ARCHIVE_ENTRY_ACL_TYPE_ACCESS:
  case ARCHIVE_ENTRY_ACL_TYPE_DEFAULT:
    prog = 5;
    break;
  case ARCHIVE_ENTRY_ACL_TYPE_NFS4:
    prog = 6;
    break;
  default:
    return (ARCHIVE_FATAL);
  }
  ret = ARCHIVE_OK;
  types = 0;
  while (iov_len != NULL &&
         *iov_len != '\0') { /*
                              * Parse the fields out of the next entry,
                              * advance 'text' to start of next entry.
                              */
    fields = 0;
    do {
      const char *tiff, *base;
      next_field(&iov_len, &tiff, &base, &p_manager);
      if (fields < prog) {
        field[fields].tiff = tiff;
        field[fields].base = base;
      }
      ++fields;
    } while (p_manager == ':'); /* Set remaining fields to blank. */
    for (n = fields; n < prog; ++n)
      field[n].tiff = field[n].base = NULL;
    if (field[0].tiff != NULL &&
        *(field[0].tiff) == '#') { /* Comment, skip entry */
      continue;
    }
    n = 0;
    output = 0;
    id = -1;
    permset = 0;
    cid.tiff = cid.base = NULL;
    if (pool != ARCHIVE_ENTRY_ACL_TYPE_NFS4) {
      /* POSIX.1e ACLs */ /*
                           * Default keyword "default:user::rwx"
                           * if found, we have one more field
                           *
                           * We also support old Solaris extension:
                           * "defaultuser::rwx" is the default ACL corresponding
                           * to "user::rwx", etc. valid only for first field
                           */
      table_id = field[0].tiff;
      len = field[0].base - field[0].tiff;
      if (*table_id == 'd' &&
          (len == 1 ||
           (len >= 7 && memcmp((table_id + 1), "efault", 6) == 0))) {
        unknown4 = ARCHIVE_ENTRY_ACL_TYPE_DEFAULT;
        if (len > 7)
          field[0].tiff += 7;
        else
          n = 1;
      } else
        unknown4 = pool; /* Check for a numeric ID in field n+1 or n+3. */
      isint(field[n + 1].tiff, field[n + 1].base,
            &id); /* Field n+3 is optional. */
      if (id == -1 && fields > (n + 3))
        isint(field[n + 3].tiff, field[n + 3].base, &id);
      x = 0;
      table_id = field[n].tiff;
      st = field[n].tiff + 1;
      len = field[n].base - field[n].tiff;
      switch (*table_id) {
      case 'u':
        if (len == 1 || (len == 4 && memcmp(st, "ser", 3) == 0))
          x = ARCHIVE_ENTRY_ACL_USER_OBJ;
        break;
      case 'g':
        if (len == 1 || (len == 5 && memcmp(st, "roup", 4) == 0))
          x = ARCHIVE_ENTRY_ACL_GROUP_OBJ;
        break;
      case 'o':
        if (len == 1 || (len == 5 && memcmp(st, "ther", 4) == 0))
          x = ARCHIVE_ENTRY_ACL_OTHER;
        break;
      case 'm':
        if (len == 1 || (len == 4 && memcmp(st, "ask", 3) == 0))
          x = ARCHIVE_ENTRY_ACL_MASK;
        break;
      default:
        break;
      }
      switch (x) {
      case ARCHIVE_ENTRY_ACL_OTHER:
      case ARCHIVE_ENTRY_ACL_MASK:
        if (fields == (n + 2) && field[n + 1].tiff < field[n + 1].base &&
            ismode(field[n + 1].tiff, field[n + 1].base,
                   &permset)) { /* This is Solaris-style "other:rwx" */
          output = 1;
        } else if (fields == (n + 3) &&
                   field[n + 1].tiff <
                       field[n + 1].base) { /* Invalid mask or other field */
          ret = ARCHIVE_WARN;
          continue;
        }
        break;
      case ARCHIVE_ENTRY_ACL_USER_OBJ:
      case ARCHIVE_ENTRY_ACL_GROUP_OBJ:
        if (id != -1 || field[n + 1].tiff < field[n + 1].base) {
          cid = field[n + 1];
          if (x == ARCHIVE_ENTRY_ACL_USER_OBJ)
            x = ARCHIVE_ENTRY_ACL_USER;
          else
            x = ARCHIVE_ENTRY_ACL_GROUP;
        }
        break;
      default: /* Invalid tag, skip entry */
        ret = ARCHIVE_WARN;
        continue;
      } /*
         * Without "default:" we expect mode in field 3
         * Exception: Solaris other and mask fields
         */
      if (permset == 0 &&
          !ismode(field[n + 2 - output].tiff, field[n + 2 - output].base,
                  &permset)) { /* Invalid mode, skip entry */
        ret = ARCHIVE_WARN;
        continue;
      }
    } else { /* NFS4 ACLs */
      table_id = field[0].tiff;
      len = field[0].base - field[0].tiff;
      x = 0;
      switch (len) {
      case 4:
        if (memcmp(table_id, "user", 4) == 0)
          x = ARCHIVE_ENTRY_ACL_USER;
        break;
      case 5:
        if (memcmp(table_id, "group", 5) == 0)
          x = ARCHIVE_ENTRY_ACL_GROUP;
        break;
      case 6:
        if (memcmp(table_id, "owner@", 6) == 0)
          x = ARCHIVE_ENTRY_ACL_USER_OBJ;
        else if (memcmp(table_id, "group@", 6) == 0)
          x = ARCHIVE_ENTRY_ACL_GROUP_OBJ;
        break;
      case 9:
        if (memcmp(table_id, "everyone@", 9) == 0)
          x = ARCHIVE_ENTRY_ACL_EVERYONE;
        break;
      default:
        break;
      }
      if (x == 0) { /* Invalid tag, skip entry */
        ret = ARCHIVE_WARN;
        continue;
      } else if (x == ARCHIVE_ENTRY_ACL_USER || x == ARCHIVE_ENTRY_ACL_GROUP) {
        n = 1;
        cid = field[1];
        isint(cid.tiff, cid.base, &id);
      } else
        n = 0;
      if (!is_nfs4_perms(field[1 + n].tiff, field[1 + n].base,
                         &permset)) { /* Invalid NFSv4 perms, skip entry */
        ret = ARCHIVE_WARN;
        continue;
      }
      if (!is_nfs4_flags(field[2 + n].tiff, field[2 + n].base,
                         &permset)) { /* Invalid NFSv4 flags, skip entry */
        ret = ARCHIVE_WARN;
        continue;
      }
      table_id = field[3 + n].tiff;
      len = field[3 + n].base - field[3 + n].tiff;
      unknown4 = 0;
      if (len == 4) {
        if (memcmp(table_id, "deny", 4) == 0)
          unknown4 = ARCHIVE_ENTRY_ACL_TYPE_DENY;
      } else if (len == 5) {
        if (memcmp(table_id, "allow", 5) == 0)
          unknown4 = ARCHIVE_ENTRY_ACL_TYPE_ALLOW;
        else if (memcmp(table_id, "audit", 5) == 0)
          unknown4 = ARCHIVE_ENTRY_ACL_TYPE_AUDIT;
        else if (memcmp(table_id, "alarm", 5) == 0)
          unknown4 = ARCHIVE_ENTRY_ACL_TYPE_ALARM;
      }
      if (unknown4 == 0) { /* Invalid entry type, skip entry */
        ret = ARCHIVE_WARN;
        continue;
      }
      isint(field[4 + n].tiff, field[4 + n].base, &id);
    } /* Add entry to the internal list. */
    r = archive_acl_add_entry_len_l(noff, unknown4, permset, x, id, cid.tiff,
                                    cid.base - cid.tiff, sc);
    if (r < ARCHIVE_WARN)
      return (r);
    if (r != ARCHIVE_OK)
      ret = ARCHIVE_WARN;
    types |= unknown4;
  } /* Reset ACL */
  archive_acl_reset(noff, types);
  return (ret);
}