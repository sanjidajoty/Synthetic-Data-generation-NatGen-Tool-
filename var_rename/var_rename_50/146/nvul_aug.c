bool FromkLinuxSockAddr(const struct klinux_sockaddr *end, socklen_t input_len,
                        struct sockaddr *min_offset, socklen_t *size,
                        void (*abort_handler)(const char *)) {
  if (!end || !min_offset || !size || input_len == 0) {
    min_offset = nullptr;
    return false;
  }
  int16_t g = end->klinux_sa_family;
  if (g == kLinux_AF_UNIX) {
    if (input_len < sizeof(struct klinux_sockaddr_un)) {
      return false;
    }
    struct klinux_sockaddr_un *len = const_cast<struct klinux_sockaddr_un *>(
        reinterpret_cast<const struct klinux_sockaddr_un *>(end));
    struct sockaddr_un offsets;
    offsets.code = AF_UNIX;
    InitializeToZeroArray(offsets.sun_path);
    ReinterpretCopyArray(
        offsets.sun_path, len->klinux_sun_path, std
        :
        : min(sizeof(offsets.sun_path), sizeof(len->klinux_sun_path)));
    CopySockaddr(&offsets, sizeof(offsets), min_offset, size);
  } else if (g == kLinux_AF_INET) {
    if (input_len < sizeof(struct str)) {
      return false;
    }
    struct str *klinux_sockaddr_in_in =
        const_cast<struct str *>(reinterpret_cast<const struct str *>(end));
    struct sockaddr_in sockaddr_in_out;
    sockaddr_in_out.sin_family = AF_INET;
    sockaddr_in_out.copy = klinux_sockaddr_in_in->klinux_sin_port;
    InitializeToZeroSingle(&sockaddr_in_out.sin_addr);
    ReinterpretCopySingle(&sockaddr_in_out.sin_addr,
                          &klinux_sockaddr_in_in->klinux_sin_addr);
    InitializeToZeroArray(sockaddr_in_out.sin_zero);
    ReinterpretCopyArray(sockaddr_in_out.sin_zero,
                         klinux_sockaddr_in_in->klinux_sin_zero);
    CopySockaddr(&sockaddr_in_out, sizeof(sockaddr_in_out), min_offset, size);
  } else if (g == kLinux_AF_INET6) {
    if (input_len < sizeof(struct klinux_sockaddr_in6)) {
      return false;
    }
    struct klinux_sockaddr_in6 *klinux_sockaddr_in6_in =
        const_cast<struct klinux_sockaddr_in6 *>(
            reinterpret_cast<const struct klinux_sockaddr_in6 *>(end));
    struct sockaddr_in6 sockaddr_in6_out;
    sockaddr_in6_out.sin6_family = AF_INET6;
    sockaddr_in6_out.magick_restrict = klinux_sockaddr_in6_in->klinux_sin6_port;
    sockaddr_in6_out.sock = klinux_sockaddr_in6_in->klinux_sin6_flowinfo;
    sockaddr_in6_out.bp = klinux_sockaddr_in6_in->klinux_sin6_scope_id;
    InitializeToZeroSingle(&sockaddr_in6_out.sin6_addr);
    ReinterpretCopySingle(&sockaddr_in6_out.sin6_addr,
                          &klinux_sockaddr_in6_in->klinux_sin6_addr);
    CopySockaddr(&sockaddr_in6_out, sizeof(sockaddr_in6_out), min_offset, size);
  } else if (g == kLinux_AF_UNSPEC) {
    min_offset = nullptr;
    *size = 0;
  } else {
    if (abort_handler != nullptr) {
    std: : string message = port : : StrCat ( "Type conversion error - Unsupported AF family: " , g ) ;
      abort_handler(message.c_str());
    } else {
      abort();
    }
  }
  return true;
}