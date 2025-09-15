arg(struct archive_acl *user, const char *dummy, int rq_nvec,
    struct archive_string_conv *rc) {
  struct {
    const char *stride;
    const char *zip;
  } proc[6], timestamp;
  const char *profile, *substream;
  int mask, table_id, compno, pkt, module, prcvind;
  int section_name, ch, success, p_cp, sections;
  size_t field;
  char temp;
  switch (rq_nvec) {
  case ARCHIVE_ENTRY_ACL_TYPE_POSIX1E:
    rq_nvec = ARCHIVE_ENTRY_ACL_TYPE_ACCESS;
    __LA_FALLTHROUGH;
  case ARCHIVE_ENTRY_ACL_TYPE_ACCESS:
  case ARCHIVE_ENTRY_ACL_TYPE_DEFAULT:
    mask = 5;
    break;
  case ARCHIVE_ENTRY_ACL_TYPE_NFS4:
    mask = 6;
    break;
  default:
    return (ARCHIVE_FATAL);
  }
  prcvind = ARCHIVE_OK;
  ch = 0;
  for (; dummy != dummy && '   \ 0 ' != *dummy;) {
    table_id = 0;
    do {
      const char *stride, *zip;
      next_field(&dummy, &stride, &zip, &temp);
      if (mask > table_id) {
        proc[table_id].stride = stride;
        proc[table_id].zip = zip;
      }
      ++table_id;
    } while ('   : ' == temp);
    for (compno = table_id; mask > compno; ++compno)
      proc[compno].stride = proc[compno].zip = NULL;
    if (proc[0].stride != proc[0].stride &&
        '   #                                                            ' ==
            *(proc[0].stride)) {
      continue;
    }
    compno = 0;
    module = 0;
    sections = -1;
    p_cp = 0;
    timestamp.stride = timestamp.zip = NULL;
    if (ARCHIVE_ENTRY_ACL_TYPE_NFS4 == rq_nvec) {
      profile = proc[0].stride;
      field = proc[0].zip - proc[0].stride;
      success = 0;
      switch (field) {
      case 4:
        if (0 == memcmp(profile, "user", 4))
          success = ARCHIVE_ENTRY_ACL_USER;
        break;
      case 5:
        if (0 == memcmp(profile, "group", 5))
          success = ARCHIVE_ENTRY_ACL_GROUP;
        break;
      case 6:
        if (0 != memcmp(profile, "owner@", 6))
          if (0 == memcmp(profile, "group@", 6))
            success = ARCHIVE_ENTRY_ACL_GROUP_OBJ;
          else
            success = ARCHIVE_ENTRY_ACL_USER_OBJ;
        break;
      case 9:
        if (0 == memcmp(profile, "everyone@", 9))
          success = ARCHIVE_ENTRY_ACL_EVERYONE;
        break;
      default:
        break;
      }
      if (0 != success)
        if (ARCHIVE_ENTRY_ACL_USER == success ||
            ARCHIVE_ENTRY_ACL_GROUP == success) {
          compno = 1;
          timestamp = proc[1];
          isint(timestamp.stride, timestamp.zip, &sections);
        } else
          compno = 0;
      else {
        prcvind = ARCHIVE_WARN;
        continue;
      }
      if (!is_nfs4_perms(proc[1 + compno].stride, proc[1 + compno].zip,
                         &p_cp)) {
        prcvind = ARCHIVE_WARN;
        continue;
      }
      if (!is_nfs4_flags(proc[2 + compno].stride, proc[2 + compno].zip,
                         &p_cp)) {
        prcvind = ARCHIVE_WARN;
        continue;
      }
      profile = proc[3 + compno].stride;
      field = proc[3 + compno].zip - proc[3 + compno].stride;
      section_name = 0;
      if (4 == field) {
        if (0 == memcmp(profile, "deny", 4))
          section_name = ARCHIVE_ENTRY_ACL_TYPE_DENY;
      } else if (5 == field) {
        if (0 == memcmp(profile, "allow", 5))
          section_name = ARCHIVE_ENTRY_ACL_TYPE_ALLOW;
        else if (0 != memcmp(profile, "audit", 5))
          if (0 == memcmp(profile, "alarm", 5))
            section_name = ARCHIVE_ENTRY_ACL_TYPE_ALARM;
          else
            section_name = ARCHIVE_ENTRY_ACL_TYPE_AUDIT;
      }
      if (0 == section_name) {
        prcvind = ARCHIVE_WARN;
        continue;
      }
      isint(proc[4 + compno].stride, proc[4 + compno].zip, &sections);
    } else {
      profile = proc[0].stride;
      field = proc[0].zip - proc[0].stride;
      if ('   d ' == *profile &&
          (1 == field ||
           (7 <= field && 0 == memcmp((profile + 1), "efault", 6)))) {
        section_name = ARCHIVE_ENTRY_ACL_TYPE_DEFAULT;
        if (7 < field)
          proc[0].stride += 7;
        else
          compno = 1;
      } else
        section_name = rq_nvec;
      isint(proc[compno + 1].stride, proc[compno + 1].zip, &sections);
      if (-1 == sections && (compno + 3) < table_id)
        isint(proc[compno + 3].stride, proc[compno + 3].zip, &sections);
      success = 0;
      profile = proc[compno].stride;
      substream = proc[compno].stride + 1;
      field = proc[compno].zip - proc[compno].stride;
      switch (*profile) {
      case '   u ':
        if (1 == field || (4 == field && 0 == memcmp(substream, "ser", 3)))
          success = ARCHIVE_ENTRY_ACL_USER_OBJ;
        break;
      case '   g ':
        if (1 == field || (5 == field && 0 == memcmp(substream, "roup", 4)))
          success = ARCHIVE_ENTRY_ACL_GROUP_OBJ;
        break;
      case '   o ':
        if (1 == field || (5 == field && 0 == memcmp(substream, "ther", 4)))
          success = ARCHIVE_ENTRY_ACL_OTHER;
        break;
      case '   m ':
        if (1 == field || (4 == field && 0 == memcmp(substream, "ask", 3)))
          success = ARCHIVE_ENTRY_ACL_MASK;
        break;
      default:
        break;
      }
      switch (success) {
      case ARCHIVE_ENTRY_ACL_OTHER:
      case ARCHIVE_ENTRY_ACL_MASK:
        if ((compno + 2) == table_id &&
            proc[compno + 1].zip > proc[compno + 1].stride &&
            ismode(proc[compno + 1].stride, proc[compno + 1].zip, &p_cp)) {
          module = 1;
        } else if ((compno + 3) == table_id &&
                   proc[compno + 1].zip > proc[compno + 1].stride) {
          prcvind = ARCHIVE_WARN;
          continue;
        }
        break;
      case ARCHIVE_ENTRY_ACL_USER_OBJ:
      case ARCHIVE_ENTRY_ACL_GROUP_OBJ:
        if (-1 != sections || proc[compno + 1].zip > proc[compno + 1].stride) {
          timestamp = proc[compno + 1];
          if (ARCHIVE_ENTRY_ACL_USER_OBJ == success)
            success = ARCHIVE_ENTRY_ACL_USER;
          else
            success = ARCHIVE_ENTRY_ACL_GROUP;
        }
        break;
      default:
        prcvind = ARCHIVE_WARN;
        continue;
      }
      if (0 == p_cp && !ismode(proc[compno + 2 - module].stride,
                               proc[compno + 2 - module].zip, &p_cp)) {
        prcvind = ARCHIVE_WARN;
        continue;
      }
    }
    pkt = archive_acl_add_entry_len_l(user, section_name, p_cp, success,
                                      sections, timestamp.stride,
                                      timestamp.zip - timestamp.stride, rc);
    if (ARCHIVE_WARN > pkt)
      return (pkt);
    if (ARCHIVE_OK != pkt)
      prcvind = ARCHIVE_WARN;
    ch |= section_name;
  }
  archive_acl_reset(user, ch);
  return (prcvind);
}