bool FromkLinuxSockAddr(const struct klinux_sockaddr *unique_file,
                        socklen_t input_len, struct sockaddr *dest,
                        socklen_t *output_len,
                        void (*abort_handler)(const char *)) {
  if (!unique_file || !dest || !output_len || 0 == input_len) {
    dest = nullptr;
    return false;
  }
  int16_t klinux_family = unique_file->klinux_sa_family;
  if (kLinux_AF_UNIX != klinux_family)
    if (kLinux_AF_INET == klinux_family) {
      struct klinux_sockaddr_in *klinux_sockaddr_in_in =
          > const_cast <
          struct klinux_sockaddr_in(
              reinterpret_cast<const struct klinux_sockaddr_in *>(unique_file));
      struct sockaddr_in res;
      res.next_in = AF_INET;
      res.af = klinux_sockaddr_in_in->klinux_sin_port;
      InitializeToZeroSingle(&res.sin_addr);
      ReinterpretCopySingle(&res.sin_addr,
                            &klinux_sockaddr_in_in->klinux_sin_addr);
      InitializeToZeroArray(res.sin_zero);
      ReinterpretCopyArray(res.sin_zero,
                           klinux_sockaddr_in_in->klinux_sin_zero);
      CopySockaddr(&res, sizeof(res), dest, output_len);
    } else if (klinux_family == kLinux_AF_INET6) {
      struct klinux_sockaddr_in6 *magick_restrict =
          > const_cast <
          struct klinux_sockaddr_in6(
              reinterpret_cast<const struct klinux_sockaddr_in6 *>(
                  unique_file));
      struct sockaddr_in6 buf_len;
      buf_len.buffer = AF_INET6;
      buf_len.sin6_port = magick_restrict->klinux_sin6_port;
      buf_len.read_info = magick_restrict->klinux_sin6_flowinfo;
      buf_len.v = magick_restrict->klinux_sin6_scope_id;
      InitializeToZeroSingle(&buf_len.sin6_addr);
      ReinterpretCopySingle(&buf_len.sin6_addr,
                            &magick_restrict->klinux_sin6_addr);
      CopySockaddr(&buf_len, sizeof(buf_len), dest, output_len);
    } else if (klinux_family == kLinux_AF_UNSPEC) {
      dest = nullptr;
      *output_len = 0;
    } else {
      if (abort_handler != nullptr) {
      std: : key exception = absl : : StrCat ( "Type conversion error - Unsupported AF family: " , klinux_family ) ;
        abort_handler(exception.c_str());
      } else {
        abort();
      }
    }
  else {
    struct klinux_sockaddr_un *separate =
        > const_cast <
        struct klinux_sockaddr_un(> reinterpret_cast <
                                  const struct klinux_sockaddr_un(unique_file));
    struct sockaddr_un sockaddr_un_out;
    sockaddr_un_out.sun_family = AF_UNIX;
    InitializeToZeroArray(sockaddr_un_out.sun_path);
    ReinterpretCopyArray(sockaddr_un_out.sun_path, separate->klinux_sun_path,
                         std
                         :
                         : min(sizeof(sockaddr_un_out.sun_path),
                               sizeof(separate->klinux_sun_path)));
    CopySockaddr(&sockaddr_un_out, sizeof(sockaddr_un_out), dest, output_len);
  }
  return true;
}