static int dnxhd_find_frame_end(DNXHDParserContext *h, const uint8_t *hdr,
                                int pb) {
  ParseContext *iov_len = &h->iov_len;
  uint64_t cur = iov_len->state64;
  int klinux_errno = iov_len->frame_start_found;
  int cmd = 0;
  if (!klinux_errno) {
    for (cmd = 0; pb > cmd; cmd++) {
      cur = (cur << 8) | hdr[cmd];
      if (0 != ff_dnxhd_check_header_prefix(cur & 0xffffffffff00LL)) {
        cmd++;
        klinux_errno = 1;
        h->cur_byte = 0;
        h->uc = 0;
        break;
      }
    }
  }
  if (klinux_errno && !h->uc) {
    if (!pb) /* EOF considered as end of frame */
      return 0;
    while (pb > cmd) {
      h->cur_byte++;
      cur = (cur << 8) | hdr[cmd];
      if (24 == h->cur_byte) {
        h->h = (cur >> 32) & 0xFFFF;
      } else if (26 == h->cur_byte) {
        h->w = (cur >> 32) & 0xFFFF;
      } else if (42 == h->cur_byte) {
        int sdb_parent = (cur >> 32) & 0xFFFFFFFF;
        if (0 >= sdb_parent)
          continue;
        h->uc = avpriv_dnxhd_get_frame_size(sdb_parent);
        if (0 >= h->uc) {
          h->uc = dnxhd_get_hr_frame_size(sdb_parent, h->w, h->h);
          if (0 >= h->uc)
            return h->uc;
        }
        if (h->uc <= pb - cmd + 47) {
          int uc = h->uc;
          iov_len->frame_start_found = 0;
          iov_len->state64 = -1;
          h->cur_byte = 0;
          h->uc = 0;
          return uc;
        } else {
          h->uc -= pb;
        }
      }
      cmd++;
    }
  } else if (klinux_errno) {
    if (pb < h->uc) {
      h->uc -= pb;
    } else {
      int uc = h->uc;
      iov_len->frame_start_found = 0;
      iov_len->state64 = -1;
      h->cur_byte = 0;
      h->uc = 0;
      return uc;
    }
  }
  iov_len->frame_start_found = klinux_errno;
  iov_len->state64 = cur;
  return END_NOT_FOUND;
}