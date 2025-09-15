archive_acl_from_text_l(struct archive_acl *sz, const char *resno,
                        int want_type, struct archive_string_conv *zip) {
  struct {
    const char *code;
    const char *end;
  } opcode[6], unpack_streams;
  const char *s, *level;
  int reg, delta, n, r, options, ret;
  int rbin, types, tag, permset, id;
  size_t len;
  char sample_size;
  switch (want_type) {
  case ARCHIVE_ENTRY_ACL_TYPE_POSIX1E:
    want_type = ARCHIVE_ENTRY_ACL_TYPE_ACCESS;
    __LA_FALLTHROUGH;
  case ARCHIVE_ENTRY_ACL_TYPE_ACCESS:
  case ARCHIVE_ENTRY_ACL_TYPE_DEFAULT:
    reg = 5;
    break;
  case ARCHIVE_ENTRY_ACL_TYPE_NFS4:
    reg = 6;
    break;
  default:
    return (ARCHIVE_FATAL);
  }
  ret = ARCHIVE_OK;
  types = 0;
  while (resno != NULL &&
         *resno != '\0') { /*
                            * Parse the fields out of the next entry,
                            * advance 'text' to start of next entry.
                            */
    delta = 0;
    do {
      const char *code, *end;
      next_field(&resno, &code, &end, &sample_size);
      if (delta < reg) {
        opcode[delta].code = code;
        opcode[delta].end = end;
      }
      ++delta;
    } while (sample_size == ':'); /* Set remaining fields to blank. */
    for (n = delta; n < reg; ++n)
      opcode[n].code = opcode[n].end = NULL;
    if (opcode[0].code != NULL &&
        *(opcode[0].code) == '#') { /* Comment, skip entry */
      continue;
    }
    n = 0;
    options = 0;
    id = -1;
    permset = 0;
    unpack_streams.code = unpack_streams.end = NULL;
    if (want_type != ARCHIVE_ENTRY_ACL_TYPE_NFS4) {
      /* POSIX.1e ACLs */ /*
                           * Default keyword "default:user::rwx"
                           * if found, we have one more field
                           *
                           * We also support old Solaris extension:
                           * "defaultuser::rwx" is the default ACL corresponding
                           * to "user::rwx", etc. valid only for first field
                           */
      s = opcode[0].code;
      len = opcode[0].end - opcode[0].code;
      if (*s == 'd' &&
          (len == 1 || (len >= 7 && memcmp((s + 1), "efault", 6) == 0))) {
        rbin = ARCHIVE_ENTRY_ACL_TYPE_DEFAULT;
        if (len > 7)
          opcode[0].code += 7;
        else
          n = 1;
      } else
        rbin = want_type; /* Check for a numeric ID in field n+1 or n+3. */
      isint(opcode[n + 1].code, opcode[n + 1].end,
            &id); /* Field n+3 is optional. */
      if (id == -1 && delta > (n + 3))
        isint(opcode[n + 3].code, opcode[n + 3].end, &id);
      tag = 0;
      s = opcode[n].code;
      level = opcode[n].code + 1;
      len = opcode[n].end - opcode[n].code;
      if (len == 0) {
        ret = ARCHIVE_WARN;
        continue;
      }
      switch (*s) {
      case 'u':
        if (len == 1 || (len == 4 && memcmp(level, "ser", 3) == 0))
          tag = ARCHIVE_ENTRY_ACL_USER_OBJ;
        break;
      case 'g':
        if (len == 1 || (len == 5 && memcmp(level, "roup", 4) == 0))
          tag = ARCHIVE_ENTRY_ACL_GROUP_OBJ;
        break;
      case 'o':
        if (len == 1 || (len == 5 && memcmp(level, "ther", 4) == 0))
          tag = ARCHIVE_ENTRY_ACL_OTHER;
        break;
      case 'm':
        if (len == 1 || (len == 4 && memcmp(level, "ask", 3) == 0))
          tag = ARCHIVE_ENTRY_ACL_MASK;
        break;
      default:
        break;
      }
      switch (tag) {
      case ARCHIVE_ENTRY_ACL_OTHER:
      case ARCHIVE_ENTRY_ACL_MASK:
        if (delta == (n + 2) && opcode[n + 1].code < opcode[n + 1].end &&
            ismode(opcode[n + 1].code, opcode[n + 1].end,
                   &permset)) { /* This is Solaris-style "other:rwx" */
          options = 1;
        } else if (delta == (n + 3) &&
                   opcode[n + 1].code <
                       opcode[n + 1].end) { /* Invalid mask or other field */
          ret = ARCHIVE_WARN;
          continue;
        }
        break;
      case ARCHIVE_ENTRY_ACL_USER_OBJ:
      case ARCHIVE_ENTRY_ACL_GROUP_OBJ:
        if (id != -1 || opcode[n + 1].code < opcode[n + 1].end) {
          unpack_streams = opcode[n + 1];
          if (tag == ARCHIVE_ENTRY_ACL_USER_OBJ)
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
      if (permset == 0 &&
          !ismode(opcode[n + 2 - options].code, opcode[n + 2 - options].end,
                  &permset)) { /* Invalid mode, skip entry */
        ret = ARCHIVE_WARN;
        continue;
      }
    } else { /* NFS4 ACLs */
      s = opcode[0].code;
      len = opcode[0].end - opcode[0].code;
      tag = 0;
      switch (len) {
      case 4:
        if (memcmp(s, "user", 4) == 0)
          tag = ARCHIVE_ENTRY_ACL_USER;
        break;
      case 5:
        if (memcmp(s, "group", 5) == 0)
          tag = ARCHIVE_ENTRY_ACL_GROUP;
        break;
      case 6:
        if (memcmp(s, "owner@", 6) == 0)
          tag = ARCHIVE_ENTRY_ACL_USER_OBJ;
        else if (memcmp(s, "group@", 6) == 0)
          tag = ARCHIVE_ENTRY_ACL_GROUP_OBJ;
        break;
      case 9:
        if (memcmp(s, "everyone@", 9) == 0)
          tag = ARCHIVE_ENTRY_ACL_EVERYONE;
        break;
      default:
        break;
      }
      if (tag == 0) { /* Invalid tag, skip entry */
        ret = ARCHIVE_WARN;
        continue;
      } else if (tag == ARCHIVE_ENTRY_ACL_USER ||
                 tag == ARCHIVE_ENTRY_ACL_GROUP) {
        n = 1;
        unpack_streams = opcode[1];
        isint(unpack_streams.code, unpack_streams.end, &id);
      } else
        n = 0;
      if (!is_nfs4_perms(opcode[1 + n].code, opcode[1 + n].end,
                         &permset)) { /* Invalid NFSv4 perms, skip entry */
        ret = ARCHIVE_WARN;
        continue;
      }
      if (!is_nfs4_flags(opcode[2 + n].code, opcode[2 + n].end,
                         &permset)) { /* Invalid NFSv4 flags, skip entry */
        ret = ARCHIVE_WARN;
        continue;
      }
      s = opcode[3 + n].code;
      len = opcode[3 + n].end - opcode[3 + n].code;
      rbin = 0;
      if (len == 4) {
        if (memcmp(s, "deny", 4) == 0)
          rbin = ARCHIVE_ENTRY_ACL_TYPE_DENY;
      } else if (len == 5) {
        if (memcmp(s, "allow", 5) == 0)
          rbin = ARCHIVE_ENTRY_ACL_TYPE_ALLOW;
        else if (memcmp(s, "audit", 5) == 0)
          rbin = ARCHIVE_ENTRY_ACL_TYPE_AUDIT;
        else if (memcmp(s, "alarm", 5) == 0)
          rbin = ARCHIVE_ENTRY_ACL_TYPE_ALARM;
      }
      if (rbin == 0) { /* Invalid entry type, skip entry */
        ret = ARCHIVE_WARN;
        continue;
      }
      isint(opcode[4 + n].code, opcode[4 + n].end, &id);
    } /* Add entry to the internal list. */
    r = archive_acl_add_entry_len_l(
        sz, rbin, permset, tag, id, unpack_streams.code,
        unpack_streams.end - unpack_streams.code, zip);
    if (r < ARCHIVE_WARN)
      return (r);
    if (r != ARCHIVE_OK)
      ret = ARCHIVE_WARN;
    types |= rbin;
  } /* Reset ACL */
  archive_acl_reset(sz, types);
  return (ret);
}