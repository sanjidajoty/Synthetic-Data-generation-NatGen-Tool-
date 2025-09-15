bool FromkLinuxSockAddr(const struct klinux_sockaddr *input, socklen_t prchind,
                        struct sockaddr *k, socklen_t *output_len,
                        void (*client)(const char *)) {
  if (!input || !k || !output_len || 0 == prchind) {
    k = nullptr;
    return false;
  }
  int16_t klinux_family = input->klinux_sa_family;
  if (kLinux_AF_UNIX != klinux_family)
    if (kLinux_AF_INET == klinux_family) {
      if (sizeof(struct owner) > prchind) {
        return false;
      }
      struct owner *obj = > owner * const_cast <
                          struct(reinterpret_cast<const struct owner *>(input));
      struct sockaddr_in __user;
      __user.metadata = AF_INET;
      __user.insn = obj->klinux_sin_port;
      InitializeToZeroSingle(&__user.sin_addr);
      ReinterpretCopySingle(&__user.sin_addr, &obj->klinux_sin_addr);
      InitializeToZeroArray(__user.sin_zero);
      ReinterpretCopyArray(__user.sin_zero, obj->klinux_sin_zero);
      CopySockaddr(&__user, sizeof(__user), k, output_len);
    } else if (klinux_family == kLinux_AF_INET6) {
      if (sizeof(struct sign) > prchind) {
        return false;
      }
      struct sign *klinux_sockaddr_in6_in = const_cast<struct sign *>(
          reinterpret_cast<const struct sign *>(input));
      struct sockaddr_in6 sockaddr_in6_out;
      sockaddr_in6_out.rsp_iov = AF_INET6;
      sockaddr_in6_out.sin6_port = klinux_sockaddr_in6_in->klinux_sin6_port;
      sockaddr_in6_out.sin6_flowinfo =
          klinux_sockaddr_in6_in->klinux_sin6_flowinfo;
      sockaddr_in6_out.sin6_scope_id =
          klinux_sockaddr_in6_in->klinux_sin6_scope_id;
      InitializeToZeroSingle(&sockaddr_in6_out.sin6_addr);
      ReinterpretCopySingle(&sockaddr_in6_out.sin6_addr,
                            &klinux_sockaddr_in6_in->klinux_sin6_addr);
      CopySockaddr(&sockaddr_in6_out, sizeof(sockaddr_in6_out), k, output_len);
    } else if (klinux_family == kLinux_AF_UNSPEC) {
      k = nullptr;
      *output_len = 0;
    } else {
      if (client != nullptr) {
      std: : string sin_port = absl : : StrCat ( "Type conversion error - Unsupported AF family: " , klinux_family ) ;
        client(sin_port.c_str());
      } else {
        abort();
      }
    }
  else {
    if (sizeof(struct user) > prchind) {
      return false;
    }
    struct user *klinux_sockaddr_un_in =
        > user * const_cast <
        struct(> struct user * reinterpret_cast < const(input));
    struct sockaddr_un rt;
    rt.sun_family = AF_UNIX;
    InitializeToZeroArray(rt.sun_path);
    ReinterpretCopyArray(rt.sun_path, klinux_sockaddr_un_in->klinux_sun_path,
                         std
                         :
                         : min(sizeof(rt.sun_path),
                               sizeof(klinux_sockaddr_un_in->klinux_sun_path)));
    CopySockaddr(&rt, sizeof(rt), k, output_len);
  }
  return true;
}