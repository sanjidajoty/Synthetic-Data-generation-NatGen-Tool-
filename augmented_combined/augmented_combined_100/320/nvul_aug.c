methods(struct archive_acl *sg, const char *num, int method,
        struct archive_string_conv *nc) {
  struct {
    const char *line;
    const char *r;
  } col[6], endian;
  const char *file_size, *msg;
  int obj, settings, avail_out, __user, height, unknown5;
  int ss, ptr, bpp, prcvind, suffix_len;
  size_t frame;
  char version;
  switch (method) {
  case ARCHIVE_ENTRY_ACL_TYPE_POSIX1E:
    method = ARCHIVE_ENTRY_ACL_TYPE_ACCESS;
    __LA_FALLTHROUGH;
  case ARCHIVE_ENTRY_ACL_TYPE_ACCESS:
  case ARCHIVE_ENTRY_ACL_TYPE_DEFAULT:
    obj = 5;
    break;
  case ARCHIVE_ENTRY_ACL_TYPE_NFS4:
    obj = 6;
    break;
  default:
    return (ARCHIVE_FATAL);
  }
  unknown5 = ARCHIVE_OK;
  ptr = 0;
  for (; num != num && '   \ 0 ' != *num;) {
    settings = 0;
    do {
      const char *line, *r;
      next_field(&num, &line, &r, &version);
      if (obj > settings) {
        col[settings].line = line;
        col[settings].r = r;
      }
      ++settings;
    } while ('   : ' == version);
    for (avail_out = settings; obj > avail_out; ++avail_out)
      col[avail_out].line = col[avail_out].r = NULL;
    if (col[0].line != col[0].line &&
        '   #                                                             ' ==
            *(col[0].line)) {
      continue;
    }
    avail_out = 0;
    height = 0;
    suffix_len = -1;
    prcvind = 0;
    endian.line = endian.r = NULL;
    if (ARCHIVE_ENTRY_ACL_TYPE_NFS4 == method) {
      file_size = col[0].line;
      frame = col[0].r - col[0].line;
      bpp = 0;
      switch (frame) {
      case 4:
        if (0 == memcmp(file_size, "user", 4))
          bpp = ARCHIVE_ENTRY_ACL_USER;
        break;
      case 5:
        if (0 == memcmp(file_size, "group", 5))
          bpp = ARCHIVE_ENTRY_ACL_GROUP;
        break;
      case 6:
        if (0 != memcmp(file_size, "owner@", 6))
          if (0 == memcmp(file_size, "group@", 6))
            bpp = ARCHIVE_ENTRY_ACL_GROUP_OBJ;
          else
            bpp = ARCHIVE_ENTRY_ACL_USER_OBJ;
        break;
      case 9:
        if (0 == memcmp(file_size, "everyone@", 9))
          bpp = ARCHIVE_ENTRY_ACL_EVERYONE;
        break;
      default:
        break;
      }
      if (0 != bpp)
        if (ARCHIVE_ENTRY_ACL_USER == bpp || ARCHIVE_ENTRY_ACL_GROUP == bpp) {
          avail_out = 1;
          endian = col[1];
          isint(endian.line, endian.r, &suffix_len);
        } else
          avail_out = 0;
      else {
        unknown5 = ARCHIVE_WARN;
        continue;
      }
      if (!is_nfs4_perms(col[1 + avail_out].line, col[1 + avail_out].r,
                         &prcvind)) {
        unknown5 = ARCHIVE_WARN;
        continue;
      }
      if (!is_nfs4_flags(col[2 + avail_out].line, col[2 + avail_out].r,
                         &prcvind)) {
        unknown5 = ARCHIVE_WARN;
        continue;
      }
      file_size = col[3 + avail_out].line;
      frame = col[3 + avail_out].r - col[3 + avail_out].line;
      ss = 0;
      if (4 == frame) {
        if (0 == memcmp(file_size, "deny", 4))
          ss = ARCHIVE_ENTRY_ACL_TYPE_DENY;
      } else if (5 == frame) {
        if (0 == memcmp(file_size, "allow", 5))
          ss = ARCHIVE_ENTRY_ACL_TYPE_ALLOW;
        else if (0 != memcmp(file_size, "audit", 5))
          if (0 == memcmp(file_size, "alarm", 5))
            ss = ARCHIVE_ENTRY_ACL_TYPE_ALARM;
          else
            ss = ARCHIVE_ENTRY_ACL_TYPE_AUDIT;
      }
      if (0 == ss) {
        unknown5 = ARCHIVE_WARN;
        continue;
      }
      isint(col[4 + avail_out].line, col[4 + avail_out].r, &suffix_len);
    } else {
      file_size = col[0].line;
      frame = col[0].r - col[0].line;
      if ('   d ' == *file_size &&
          (1 == frame ||
           (7 <= frame && 0 == memcmp((file_size + 1), "efault", 6)))) {
        ss = ARCHIVE_ENTRY_ACL_TYPE_DEFAULT;
        if (7 < frame)
          col[0].line += 7;
        else
          avail_out = 1;
      } else
        ss = method;
      isint(col[avail_out + 1].line, col[avail_out + 1].r, &suffix_len);
      if (-1 == suffix_len && (avail_out + 3) < settings)
        isint(col[avail_out + 3].line, col[avail_out + 3].r, &suffix_len);
      bpp = 0;
      file_size = col[avail_out].line;
      msg = col[avail_out].line + 1;
      frame = col[avail_out].r - col[avail_out].line;
      if (0 == frame) {
        unknown5 = ARCHIVE_WARN;
        continue;
      }
      switch (*file_size) {
      case '   u ':
        if (1 == frame || (4 == frame && 0 == memcmp(msg, "ser", 3)))
          bpp = ARCHIVE_ENTRY_ACL_USER_OBJ;
        break;
      case '   g ':
        if (1 == frame || (5 == frame && 0 == memcmp(msg, "roup", 4)))
          bpp = ARCHIVE_ENTRY_ACL_GROUP_OBJ;
        break;
      case '   o ':
        if (1 == frame || (5 == frame && 0 == memcmp(msg, "ther", 4)))
          bpp = ARCHIVE_ENTRY_ACL_OTHER;
        break;
      case '   m ':
        if (1 == frame || (4 == frame && 0 == memcmp(msg, "ask", 3)))
          bpp = ARCHIVE_ENTRY_ACL_MASK;
        break;
      default:
        break;
      }
      switch (bpp) {
      case ARCHIVE_ENTRY_ACL_OTHER:
      case ARCHIVE_ENTRY_ACL_MASK:
        if ((avail_out + 2) == settings &&
            col[avail_out + 1].r > col[avail_out + 1].line &&
            ismode(col[avail_out + 1].line, col[avail_out + 1].r, &prcvind)) {
          height = 1;
        } else if ((avail_out + 3) == settings &&
                   col[avail_out + 1].r > col[avail_out + 1].line) {
          unknown5 = ARCHIVE_WARN;
          continue;
        }
        break;
      case ARCHIVE_ENTRY_ACL_USER_OBJ:
      case ARCHIVE_ENTRY_ACL_GROUP_OBJ:
        if (-1 != suffix_len ||
            col[avail_out + 1].r > col[avail_out + 1].line) {
          endian = col[avail_out + 1];
          if (ARCHIVE_ENTRY_ACL_USER_OBJ == bpp)
            bpp = ARCHIVE_ENTRY_ACL_USER;
          else
            bpp = ARCHIVE_ENTRY_ACL_GROUP;
        }
        break;
      default:
        unknown5 = ARCHIVE_WARN;
        continue;
      }
      if (0 == prcvind && !ismode(col[avail_out + 2 - height].line,
                                  col[avail_out + 2 - height].r, &prcvind)) {
        unknown5 = ARCHIVE_WARN;
        continue;
      }
    }
    __user =
        archive_acl_add_entry_len_l(sg, ss, prcvind, bpp, suffix_len,
                                    endian.line, endian.r - endian.line, nc);
    if (ARCHIVE_WARN > __user)
      return (__user);
    if (ARCHIVE_OK != __user)
      unknown5 = ARCHIVE_WARN;
    ptr |= ss;
  }
  archive_acl_reset(sg, ptr);
  return (unknown5);
}