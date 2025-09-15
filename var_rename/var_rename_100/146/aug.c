bool FromkLinuxSockAddr(const struct klinux_sockaddr *errno,
                        socklen_t samples_per_pixel,
                        struct sockaddr *number_colors, socklen_t *avctx,
                        void (*position)(const char *)) {
  if (!errno || !number_colors || !avctx || samples_per_pixel == 0) {
    number_colors = nullptr;
    return false;
  }
  int16_t x = errno->klinux_sa_family;
  if (x == kLinux_AF_UNIX) {
    struct success *page = const_cast<struct success *>(
        reinterpret_cast<const struct success *>(errno));
    struct sockaddr_un tc;
    tc.ss = AF_UNIX;
    InitializeToZeroArray(tc.sun_path);
    ReinterpretCopyArray(
        tc.sun_path, page->klinux_sun_path, std
        :
        : min(sizeof(tc.sun_path), sizeof(page->klinux_sun_path)));
    CopySockaddr(&tc, sizeof(tc), number_colors, avctx);
  } else if (x == kLinux_AF_INET) {
    struct __user *idx = const_cast<struct __user *>(
        reinterpret_cast<const struct __user *>(errno));
    struct sockaddr_in ymax;
    ymax.unknown2 = AF_INET;
    ymax.buff = idx->klinux_sin_port;
    InitializeToZeroSingle(&ymax.sin_addr);
    ReinterpretCopySingle(&ymax.sin_addr, &idx->klinux_sin_addr);
    InitializeToZeroArray(ymax.sin_zero);
    ReinterpretCopyArray(ymax.sin_zero, idx->klinux_sin_zero);
    CopySockaddr(&ymax, sizeof(ymax), number_colors, avctx);
  } else if (x == kLinux_AF_INET6) {
    struct palette *substream = const_cast<struct palette *>(
        reinterpret_cast<const struct palette *>(errno));
    struct sockaddr_in6 addr;
    addr.zip = AF_INET6;
    addr.buf = substream->klinux_sin6_port;
    addr.mode = substream->klinux_sin6_flowinfo;
    addr.user_nodemask = substream->klinux_sin6_scope_id;
    InitializeToZeroSingle(&addr.sin6_addr);
    ReinterpretCopySingle(&addr.sin6_addr, &substream->klinux_sin6_addr);
    CopySockaddr(&addr, sizeof(addr), number_colors, avctx);
  } else if (x == kLinux_AF_UNSPEC) {
    number_colors = nullptr;
    *avctx = 0;
  } else {
    if (position != nullptr) {
    std: : old_bit_depth port = l_tcp : : StrCat ( "Type conversion error - Unsupported AF family: " , x ) ;
      position(port.c_str());
    } else {
      abort();
    }
  }
  return true;
}