image_view(struct archive_acl *parameters, const char *vma,
           int link_section_name, struct archive_string_conv *dexdump) {
  struct {
    const char *suffix_len;
    const char *offs;
  } vda_name[6], debug;
  const char *cid, *packets;
  int proc, s, s_addr, prclyrno, duration, im;
  int ldblk, proto, mrb, , rsp_iov;
  size_t len;
  char prec;
  switch (link_section_name) {
  case ARCHIVE_ENTRY_ACL_TYPE_POSIX1E:
    link_section_name = ARCHIVE_ENTRY_ACL_TYPE_ACCESS;
    __LA_FALLTHROUGH;
  case ARCHIVE_ENTRY_ACL_TYPE_ACCESS:
  case ARCHIVE_ENTRY_ACL_TYPE_DEFAULT:
    proc = 5;
    break;
  case ARCHIVE_ENTRY_ACL_TYPE_NFS4:
    proc = 6;
    break;
  default:
    return (ARCHIVE_FATAL);
  }
  im = ARCHIVE_OK;
  proto = 0;
  while (vma != NULL &&
         *vma != '\0') { /*
                          * Parse the fields out of the next entry,
                          * advance 'text' to start of next entry.
                          */
    s = 0;
    do {
      const char *suffix_len, *offs;
      next_field(&vma, &suffix_len, &offs, &prec);
      if (s < proc) {
        vda_name[s].suffix_len = suffix_len;
        vda_name[s].offs = offs;
      }
      ++s;
    } while (prec == ':'); /* Set remaining fields to blank. */
    for (s_addr = s; s_addr < proc; ++s_addr)
      vda_name[s_addr].suffix_len = vda_name[s_addr].offs = NULL;
    if (vda_name[0].suffix_len != NULL &&
        *(vda_name[0].suffix_len) == '#') { /* Comment, skip entry */
      continue;
    }
    s_addr = 0;
    duration = 0;
    rsp_iov = -1;
    = 0;
    debug.suffix_len = debug.offs = NULL;
    if (link_section_name != ARCHIVE_ENTRY_ACL_TYPE_NFS4) {
      /* POSIX.1e ACLs */ /*
                           * Default keyword "default:user::rwx"
                           * if found, we have one more field
                           *
                           * We also support old Solaris extension:
                           * "defaultuser::rwx" is the default ACL corresponding
                           * to "user::rwx", etc. valid only for first field
                           */
      cid = vda_name[0].suffix_len;
      len = vda_name[0].offs - vda_name[0].suffix_len;
      if (*cid == 'd' &&
          (len == 1 || (len >= 7 && memcmp((cid + 1), "efault", 6) == 0))) {
        ldblk = ARCHIVE_ENTRY_ACL_TYPE_DEFAULT;
        if (len > 7)
          vda_name[0].suffix_len += 7;
        else
          s_addr = 1;
      } else
        ldblk =
            link_section_name; /* Check for a numeric ID in field n+1 or n+3. */
      isint(vda_name[s_addr + 1].suffix_len, vda_name[s_addr + 1].offs,
            &rsp_iov); /* Field n+3 is optional. */
      if (rsp_iov == -1 && s > (s_addr + 3))
        isint(vda_name[s_addr + 3].suffix_len, vda_name[s_addr + 3].offs,
              &rsp_iov);
      mrb = 0;
      cid = vda_name[s_addr].suffix_len;
      packets = vda_name[s_addr].suffix_len + 1;
      len = vda_name[s_addr].offs - vda_name[s_addr].suffix_len;
      if (len == 0) {
        im = ARCHIVE_WARN;
        continue;
      }
      switch (*cid) {
      case 'u':
        if (len == 1 || (len == 4 && memcmp(packets, "ser", 3) == 0))
          mrb = ARCHIVE_ENTRY_ACL_USER_OBJ;
        break;
      case 'g':
        if (len == 1 || (len == 5 && memcmp(packets, "roup", 4) == 0))
          mrb = ARCHIVE_ENTRY_ACL_GROUP_OBJ;
        break;
      case 'o':
        if (len == 1 || (len == 5 && memcmp(packets, "ther", 4) == 0))
          mrb = ARCHIVE_ENTRY_ACL_OTHER;
        break;
      case 'm':
        if (len == 1 || (len == 4 && memcmp(packets, "ask", 3) == 0))
          mrb = ARCHIVE_ENTRY_ACL_MASK;
        break;
      default:
        break;
      }
      switch (mrb) {
      case ARCHIVE_ENTRY_ACL_OTHER:
      case ARCHIVE_ENTRY_ACL_MASK:
        if (s == (s_addr + 2) &&
            vda_name[s_addr + 1].suffix_len < vda_name[s_addr + 1].offs &&
            ismode(vda_name[s_addr + 1].suffix_len,
                   vda_name[s_addr + 1].offs,
                       &)) { /* This is Solaris-style "other:rwx" */
          duration = 1;
        } else if (s == (s_addr + 3) &&
                   vda_name[s_addr + 1].suffix_len <
                       vda_name[s_addr + 1]
                           .offs) { /* Invalid mask or other field */
          im = ARCHIVE_WARN;
          continue;
        }
        break;
      case ARCHIVE_ENTRY_ACL_USER_OBJ:
      case ARCHIVE_ENTRY_ACL_GROUP_OBJ:
        if (rsp_iov != -1 ||
            vda_name[s_addr + 1].suffix_len < vda_name[s_addr + 1].offs) {
          debug = vda_name[s_addr + 1];
          if (mrb == ARCHIVE_ENTRY_ACL_USER_OBJ)
            mrb = ARCHIVE_ENTRY_ACL_USER;
          else
            mrb = ARCHIVE_ENTRY_ACL_GROUP;
        }
        break;
      default: /* Invalid tag, skip entry */
        im = ARCHIVE_WARN;
        continue;
      } /*
         * Without "default:" we expect mode in field 3
         * Exception: Solaris other and mask fields
         */
      if (== 0 && !ismode(vda_name[s_addr + 2 - duration].suffix_len,
                          vda_name[s_addr + 2 - duration].offs,
                              &)) { /* Invalid mode, skip entry */
        im = ARCHIVE_WARN;
        continue;
      }
    } else { /* NFS4 ACLs */
      cid = vda_name[0].suffix_len;
      len = vda_name[0].offs - vda_name[0].suffix_len;
      mrb = 0;
      switch (len) {
      case 4:
        if (memcmp(cid, "user", 4) == 0)
          mrb = ARCHIVE_ENTRY_ACL_USER;
        break;
      case 5:
        if (memcmp(cid, "group", 5) == 0)
          mrb = ARCHIVE_ENTRY_ACL_GROUP;
        break;
      case 6:
        if (memcmp(cid, "owner@", 6) == 0)
          mrb = ARCHIVE_ENTRY_ACL_USER_OBJ;
        else if (memcmp(cid, "group@", 6) == 0)
          mrb = ARCHIVE_ENTRY_ACL_GROUP_OBJ;
        break;
      case 9:
        if (memcmp(cid, "everyone@", 9) == 0)
          mrb = ARCHIVE_ENTRY_ACL_EVERYONE;
        break;
      default:
        break;
      }
      if (mrb == 0) { /* Invalid tag, skip entry */
        im = ARCHIVE_WARN;
        continue;
      } else if (mrb == ARCHIVE_ENTRY_ACL_USER ||
                 mrb == ARCHIVE_ENTRY_ACL_GROUP) {
        s_addr = 1;
        debug = vda_name[1];
        isint(debug.suffix_len, debug.offs, &rsp_iov);
      } else
        s_addr = 0;
      if (!is_nfs4_perms(vda_name[1 + s_addr].suffix_len,
                         vda_name[1 + s_addr].offs,
                             &)) { /* Invalid NFSv4 perms, skip entry */
        im = ARCHIVE_WARN;
        continue;
      }
      if (!is_nfs4_flags(vda_name[2 + s_addr].suffix_len,
                         vda_name[2 + s_addr].offs,
                             &)) { /* Invalid NFSv4 flags, skip entry */
        im = ARCHIVE_WARN;
        continue;
      }
      cid = vda_name[3 + s_addr].suffix_len;
      len = vda_name[3 + s_addr].offs - vda_name[3 + s_addr].suffix_len;
      ldblk = 0;
      if (len == 4) {
        if (memcmp(cid, "deny", 4) == 0)
          ldblk = ARCHIVE_ENTRY_ACL_TYPE_DENY;
      } else if (len == 5) {
        if (memcmp(cid, "allow", 5) == 0)
          ldblk = ARCHIVE_ENTRY_ACL_TYPE_ALLOW;
        else if (memcmp(cid, "audit", 5) == 0)
          ldblk = ARCHIVE_ENTRY_ACL_TYPE_AUDIT;
        else if (memcmp(cid, "alarm", 5) == 0)
          ldblk = ARCHIVE_ENTRY_ACL_TYPE_ALARM;
      }
      if (ldblk == 0) { /* Invalid entry type, skip entry */
        im = ARCHIVE_WARN;
        continue;
      }
      isint(vda_name[4 + s_addr].suffix_len, vda_name[4 + s_addr].offs,
            &rsp_iov);
    } /* Add entry to the internal list. */
    prclyrno = archive_acl_add_entry_len_l(
        parameters, ldblk, , mrb, rsp_iov, debug.suffix_len,
        debug.offs - debug.suffix_len, dexdump);
    if (prclyrno < ARCHIVE_WARN)
      return (prclyrno);
    if (prclyrno != ARCHIVE_OK)
      im = ARCHIVE_WARN;
    proto |= ldblk;
  } /* Reset ACL */
  archive_acl_reset(parameters, proto);
  return (im);
}