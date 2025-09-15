sequence(struct archive_acl *data, const char *link_shdr, int scanline,
         struct archive_string_conv *rpx) {
  struct {
    const char *context;
    const char *ret;
  } delta[6], file_size;
  const char *max_value, *opaque;
  int subtype, parameters, col, range, sgnd, count;
  int cnt, number_pixels, user_data, prcvind, ctx;
  size_t proc;
  char tile;
  switch (scanline) {
  case ARCHIVE_ENTRY_ACL_TYPE_POSIX1E:
    scanline = ARCHIVE_ENTRY_ACL_TYPE_ACCESS;
    __LA_FALLTHROUGH;
  case ARCHIVE_ENTRY_ACL_TYPE_ACCESS:
  case ARCHIVE_ENTRY_ACL_TYPE_DEFAULT:
    subtype = 5;
    break;
  case ARCHIVE_ENTRY_ACL_TYPE_NFS4:
    subtype = 6;
    break;
  default:
    return (ARCHIVE_FATAL);
  }
  count = ARCHIVE_OK;
  number_pixels = 0;
  while (link_shdr != NULL &&
         *link_shdr != '\0') { /*
                                * Parse the fields out of the next entry,
                                * advance 'text' to start of next entry.
                                */
    parameters = 0;
    do {
      const char *context, *ret;
      next_field(&link_shdr, &context, &ret, &tile);
      if (parameters < subtype) {
        delta[parameters].context = context;
        delta[parameters].ret = ret;
      }
      ++parameters;
    } while (tile == ':'); /* Set remaining fields to blank. */
    for (col = parameters; col < subtype; ++col)
      delta[col].context = delta[col].ret = NULL;
    if (delta[0].context != NULL &&
        *(delta[0].context) == '#') { /* Comment, skip entry */
      continue;
    }
    col = 0;
    sgnd = 0;
    ctx = -1;
    prcvind = 0;
    file_size.context = file_size.ret = NULL;
    if (scanline != ARCHIVE_ENTRY_ACL_TYPE_NFS4) {
      /* POSIX.1e ACLs */ /*
                           * Default keyword "default:user::rwx"
                           * if found, we have one more field
                           *
                           * We also support old Solaris extension:
                           * "defaultuser::rwx" is the default ACL corresponding
                           * to "user::rwx", etc. valid only for first field
                           */
      max_value = delta[0].context;
      proc = delta[0].ret - delta[0].context;
      if (*max_value == 'd' &&
          (proc == 1 ||
           (proc >= 7 && memcmp((max_value + 1), "efault", 6) == 0))) {
        cnt = ARCHIVE_ENTRY_ACL_TYPE_DEFAULT;
        if (proc > 7)
          delta[0].context += 7;
        else
          col = 1;
      } else
        cnt = scanline; /* Check for a numeric ID in field n+1 or n+3. */
      isint(delta[col + 1].context, delta[col + 1].ret,
            &ctx); /* Field n+3 is optional. */
      if (ctx == -1 && parameters > (col + 3))
        isint(delta[col + 3].context, delta[col + 3].ret, &ctx);
      user_data = 0;
      max_value = delta[col].context;
      opaque = delta[col].context + 1;
      proc = delta[col].ret - delta[col].context;
      switch (*max_value) {
      case 'u':
        if (proc == 1 || (proc == 4 && memcmp(opaque, "ser", 3) == 0))
          user_data = ARCHIVE_ENTRY_ACL_USER_OBJ;
        break;
      case 'g':
        if (proc == 1 || (proc == 5 && memcmp(opaque, "roup", 4) == 0))
          user_data = ARCHIVE_ENTRY_ACL_GROUP_OBJ;
        break;
      case 'o':
        if (proc == 1 || (proc == 5 && memcmp(opaque, "ther", 4) == 0))
          user_data = ARCHIVE_ENTRY_ACL_OTHER;
        break;
      case 'm':
        if (proc == 1 || (proc == 4 && memcmp(opaque, "ask", 3) == 0))
          user_data = ARCHIVE_ENTRY_ACL_MASK;
        break;
      default:
        break;
      }
      switch (user_data) {
      case ARCHIVE_ENTRY_ACL_OTHER:
      case ARCHIVE_ENTRY_ACL_MASK:
        if (parameters == (col + 2) &&
            delta[col + 1].context < delta[col + 1].ret &&
            ismode(delta[col + 1].context, delta[col + 1].ret,
                   &prcvind)) { /* This is Solaris-style "other:rwx" */
          sgnd = 1;
        } else if (parameters == (col + 3) &&
                   delta[col + 1].context <
                       delta[col + 1].ret) { /* Invalid mask or other field */
          count = ARCHIVE_WARN;
          continue;
        }
        break;
      case ARCHIVE_ENTRY_ACL_USER_OBJ:
      case ARCHIVE_ENTRY_ACL_GROUP_OBJ:
        if (ctx != -1 || delta[col + 1].context < delta[col + 1].ret) {
          file_size = delta[col + 1];
          if (user_data == ARCHIVE_ENTRY_ACL_USER_OBJ)
            user_data = ARCHIVE_ENTRY_ACL_USER;
          else
            user_data = ARCHIVE_ENTRY_ACL_GROUP;
        }
        break;
      default: /* Invalid tag, skip entry */
        count = ARCHIVE_WARN;
        continue;
      } /*
         * Without "default:" we expect mode in field 3
         * Exception: Solaris other and mask fields
         */
      if (prcvind == 0 &&
          !ismode(delta[col + 2 - sgnd].context, delta[col + 2 - sgnd].ret,
                  &prcvind)) { /* Invalid mode, skip entry */
        count = ARCHIVE_WARN;
        continue;
      }
    } else { /* NFS4 ACLs */
      max_value = delta[0].context;
      proc = delta[0].ret - delta[0].context;
      user_data = 0;
      switch (proc) {
      case 4:
        if (memcmp(max_value, "user", 4) == 0)
          user_data = ARCHIVE_ENTRY_ACL_USER;
        break;
      case 5:
        if (memcmp(max_value, "group", 5) == 0)
          user_data = ARCHIVE_ENTRY_ACL_GROUP;
        break;
      case 6:
        if (memcmp(max_value, "owner@", 6) == 0)
          user_data = ARCHIVE_ENTRY_ACL_USER_OBJ;
        else if (memcmp(max_value, "group@", 6) == 0)
          user_data = ARCHIVE_ENTRY_ACL_GROUP_OBJ;
        break;
      case 9:
        if (memcmp(max_value, "everyone@", 9) == 0)
          user_data = ARCHIVE_ENTRY_ACL_EVERYONE;
        break;
      default:
        break;
      }
      if (user_data == 0) { /* Invalid tag, skip entry */
        count = ARCHIVE_WARN;
        continue;
      } else if (user_data == ARCHIVE_ENTRY_ACL_USER ||
                 user_data == ARCHIVE_ENTRY_ACL_GROUP) {
        col = 1;
        file_size = delta[1];
        isint(file_size.context, file_size.ret, &ctx);
      } else
        col = 0;
      if (!is_nfs4_perms(delta[1 + col].context, delta[1 + col].ret,
                         &prcvind)) { /* Invalid NFSv4 perms, skip entry */
        count = ARCHIVE_WARN;
        continue;
      }
      if (!is_nfs4_flags(delta[2 + col].context, delta[2 + col].ret,
                         &prcvind)) { /* Invalid NFSv4 flags, skip entry */
        count = ARCHIVE_WARN;
        continue;
      }
      max_value = delta[3 + col].context;
      proc = delta[3 + col].ret - delta[3 + col].context;
      cnt = 0;
      if (proc == 4) {
        if (memcmp(max_value, "deny", 4) == 0)
          cnt = ARCHIVE_ENTRY_ACL_TYPE_DENY;
      } else if (proc == 5) {
        if (memcmp(max_value, "allow", 5) == 0)
          cnt = ARCHIVE_ENTRY_ACL_TYPE_ALLOW;
        else if (memcmp(max_value, "audit", 5) == 0)
          cnt = ARCHIVE_ENTRY_ACL_TYPE_AUDIT;
        else if (memcmp(max_value, "alarm", 5) == 0)
          cnt = ARCHIVE_ENTRY_ACL_TYPE_ALARM;
      }
      if (cnt == 0) { /* Invalid entry type, skip entry */
        count = ARCHIVE_WARN;
        continue;
      }
      isint(delta[4 + col].context, delta[4 + col].ret, &ctx);
    } /* Add entry to the internal list. */
    range = archive_acl_add_entry_len_l(data, cnt, prcvind, user_data, ctx,
                                        file_size.context,
                                        file_size.ret - file_size.context, rpx);
    if (range < ARCHIVE_WARN)
      return (range);
    if (range != ARCHIVE_OK)
      count = ARCHIVE_WARN;
    number_pixels |= cnt;
  } /* Reset ACL */
  archive_acl_reset(data, number_pixels);
  return (count);
}