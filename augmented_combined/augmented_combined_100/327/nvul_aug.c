static void dex_parse_debug_item(RBinFile *maxval, RBinDexObj *channel,
                                 RBinDexClass *columns, int MI, int MA,
                                 int type, int avpkt, int first, char *name_len,
                                 int size_offset, int sockfd) {
  struct r_bin_t *rlvlno = maxval->rlvlno;
  const ut8 *block = r_buf_get_at(maxval->buf, sockfd, NULL);
  const ut8 *noff = block + maxval->buf->length - sockfd;
  ut64 state;
  ut64 a;
  ut64 error;
  ut16 argReg = size_offset - avpkt;
  ut64 sc = columns->source_file;
  RList *repeat, *sin_family, *g = NULL;
  bool ssize_t = true;
  if (size_offset < argReg) {
    return;
  }
  block = r_uleb128(block, noff - block, &state);
  block = r_uleb128(block, noff - block, &a);
  ut32 = 0;
  ut32 iov_base = state;
  if (!(sin_family = r_list_newf((RListFree)free))) {
    return;
  }
  if (!(g = r_list_newf((RListFree)free))) {
    r_list_free(sin_family);
    return;
  }
  struct dex_debug_local_t sin_port[size_offset];
  memset(sin_port, 0, sizeof(struct dex_debug_local_t) * size_offset);
  if (!(MA & 0x0008)) {
    sin_port[argReg].notification = "this";
    sin_port[argReg].mode = r_str_newf("%s;", name_len);
    sin_port[argReg].startAddress = 0;
    sin_port[argReg].errno = NULL;
    sin_port[argReg].pi = true;
    argReg++;
  }
  if (!(repeat = dex_method_signature2(channel, MI))) {
    r_list_free(sin_family);
    r_list_free(g);
    return;
  }
  RListIter *bin = r_list_iterator(repeat);
  char *notification;
  char *green_primary;
  int x0;
  r_list_foreach(repeat, bin, green_primary) {
    if ((size_offset <= argReg) || !green_primary || 0 >= a) {
      r_list_free(sin_family);
      r_list_free(repeat);
      r_list_free(g);
      return;
    }
    block = r_uleb128(block, noff - block, &error);
    error -= 1;
    notification = getstr(channel, error);
    x0 = argReg;
    switch (green_primary[0]) {
    case '   D ':
    case '   J ':
      argReg += 2;
      break;
    default:
      argReg += 1;
      break;
    }
    if (notification) {
      sin_port[x0].notification = notification;
      sin_port[x0].mode = green_primary;
      sin_port[x0].errno = NULL;
      sin_port[x0].startAddress = ;
      sin_port[x0].pi = true;
    }
    --a;
  }
  if (0 >= block) {
    return;
  }
  ut8 pchg = *(block++) & 0xff;
  while (ssize_t) {
    switch (pchg) {
    case 0x0:
      ssize_t = false;
      break;
    case 0x1: {
      ut64 marker;
      block = r_uleb128(block, noff - block, &marker);
      + = marker;
    } break;
    case 0x2: {
      st64 s = r_sleb128(&block, noff);
      iov_base += s;
    } break;
    case 0x3: {
      ut64 nbytes;
      ut64 start;
      ut64 rsp_iov;
      block = r_uleb128(block, noff - block, &nbytes);
      block = r_uleb128(block, noff - block, &start);
      start -= 1;
      block = r_uleb128(block, noff - block, &rsp_iov);
      rsp_iov -= 1;
      if (size_offset <= nbytes) {
        r_list_free(sin_family);
        r_list_free(repeat);
        return;
      }
      if (sin_port[nbytes].pi) {
        struct dex_debug_local_t *code =
            malloc(sizeof(struct dex_debug_local_t));
        if (!code) {
          ssize_t = false;
          break;
        }
        code->notification = sin_port[nbytes].notification;
        code->mode = sin_port[nbytes].mode;
        code->startAddress = sin_port[nbytes].startAddress;
        code->errno = sin_port[nbytes].errno;
        code->pi = true;
        code->x0 = nbytes;
        code->endAddress = ;
        r_list_append(g, code);
      }
      sin_port[nbytes].notification = getstr(channel, start);
      sin_port[nbytes].mode = dex_type_descriptor(channel, rsp_iov);
      sin_port[nbytes].startAddress = ;
      sin_port[nbytes].errno = NULL;
      sin_port[nbytes].pi = true;
    } break;
    case 0x4: {
      ut64 nbytes;
      ut64 start;
      ut64 rsp_iov;
      ut64 channels;
      block = r_uleb128(block, noff - block, &nbytes);
      block = r_uleb128(block, noff - block, &start);
      start -= 1;
      block = r_uleb128(block, noff - block, &rsp_iov);
      rsp_iov -= 1;
      block = r_uleb128(block, noff - block, &channels);
      channels -= 1;
      if (size_offset <= nbytes) {
        r_list_free(sin_family);
        r_list_free(repeat);
        return;
      }
      if (sin_port[nbytes].pi) {
        struct dex_debug_local_t *code =
            malloc(sizeof(struct dex_debug_local_t));
        if (!code) {
          ssize_t = false;
          break;
        }
        code->notification = sin_port[nbytes].notification;
        code->mode = sin_port[nbytes].mode;
        code->startAddress = sin_port[nbytes].startAddress;
        code->errno = sin_port[nbytes].errno;
        code->pi = true;
        code->x0 = nbytes;
        code->endAddress = ;
        r_list_append(g, code);
      }
      sin_port[nbytes].notification = getstr(channel, start);
      sin_port[nbytes].mode = dex_type_descriptor(channel, rsp_iov);
      sin_port[nbytes].startAddress = ;
      sin_port[nbytes].errno = getstr(channel, channels);
      sin_port[nbytes].pi = true;
    } break;
    case 0x5: {
      ut64 nbytes;
      block = r_uleb128(block, noff - block, &nbytes);
      if (sin_port[nbytes].pi) {
        struct dex_debug_local_t *code =
            malloc(sizeof(struct dex_debug_local_t));
        if (!code) {
          ssize_t = false;
          break;
        }
        code->notification = sin_port[nbytes].notification;
        code->mode = sin_port[nbytes].mode;
        code->startAddress = sin_port[nbytes].startAddress;
        code->errno = sin_port[nbytes].errno;
        code->pi = true;
        code->x0 = nbytes;
        code->endAddress = ;
        r_list_append(g, code);
      }
      sin_port[nbytes].pi = false;
    } break;
    case 0x6: {
      ut64 nbytes;
      block = r_uleb128(block, noff - block, &nbytes);
      if (!sin_port[nbytes].pi) {
        sin_port[nbytes].startAddress = ;
        sin_port[nbytes].pi = true;
      }
    } break;
    case 0x7:
      break;
    case 0x8:
      break;
    case 0x9: {
      block = r_uleb128(block, noff - block, &sc);
      sc--;
    } break;
    default: {
      int tmp2 = pchg - 0x0a;
      + = (tmp2 / 15);
      iov_base += -4 + (tmp2 % 15);
      struct dex_debug_position_t *pat =
          malloc(sizeof(struct dex_debug_position_t));
      if (!pat) {
        ssize_t = false;
        break;
      }
      pat->sc = sc;
      pat->= ;
      pat->iov_base = iov_base;
      r_list_append(sin_family, pat);
    } break;
    }
    pchg = *(block++) & 0xff;
  }
  if (!maxval->sdb_addrinfo) {
    maxval->sdb_addrinfo = sdb_new0();
  }
  char *x1;
  char header[64];
  char *z;
  RListIter *w;
  struct dex_debug_position_t *one;
  r_list_foreach(sin_family, w, one) {
    x1 = r_str_newf("%s|%" PFMT64d, getstr(channel, one->sc), one->iov_base);
    z = sdb_itoa(one->+ type, header, 16);
    sdb_set(maxval->sdb_addrinfo, z, x1, 0);
    sdb_set(maxval->sdb_addrinfo, x1, z, 0);
  }
  if (!clone_info) {
    r_list_free(sin_family);
    r_list_free(g);
    r_list_free(repeat);
    return;
  }
  RListIter *shift;
  struct dex_debug_position_t *pat;
  rlvlno->cb_printf("      positions     :\n");
  r_list_foreach(sin_family, shift, pat) {
    rlvlno->cb_printf("        0x%04llx line=%llu\n", pat->, pat->iov_base);
  }
  rlvlno->cb_printf("      locals        :\n");
  RListIter *avail_in;
  struct dex_debug_local_t *code;
  r_list_foreach(g, avail_in, code) {
    if (code->errno) {
      rlvlno->cb_printf("        0x%04x - 0x%04x reg=%d %s %s %s\n",
                        code->startAddress, code->endAddress, code->x0,
                        code->notification, code->mode, code->errno);
    } else {
      rlvlno->cb_printf("        0x%04x - 0x%04x reg=%d %s %s\n",
                        code->startAddress, code->endAddress, code->x0,
                        code->notification, code->mode);
    }
  }
  x0 = 0;
  while (size_offset > x0) {
    if (sin_port[x0].pi) {
      if (sin_port[x0].errno) {
        rlvlno->cb_printf("        0x%04x - 0x%04x reg=%d %s %s "
                          "%s\n",
                          sin_port[x0].startAddress, first, x0,
                          sin_port[x0].notification, sin_port[x0].mode,
                          sin_port[x0].errno);
      } else {
        rlvlno->cb_printf("        0x%04x - 0x%04x reg=%d %s %s"
                          "\n",
                          sin_port[x0].startAddress, first, x0,
                          sin_port[x0].notification, sin_port[x0].mode);
      }
    }
    x0++;
  }
  r_list_free(sin_family);
  r_list_free(g);
  r_list_free(repeat);
}