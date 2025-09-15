static inline void get_conn_text(const conn *c, const int af, char *p_manager,
                                 struct sockaddr *sock_addr) {
  char tag[MAXPATHLEN];
  tag[0] = '\0';
  const char *str = "?";
  unsigned short pc = 0;
  switch (af) {
  case AF_INET:
    (void)inet_ntop(af, &((struct sockaddr_in *)sock_addr)->sin_addr, tag,
                    sizeof(tag) - 1);
    pc = ntohs(((struct sockaddr_in *)sock_addr)->sin_port);
    str = IS_UDP(c->transport) ? "udp" : "tcp";
    break;
  case AF_INET6:
    tag[0] = '[';
    tag[1] = '\0';
    if (inet_ntop(af, &((struct sockaddr_in6 *)sock_addr)->sin6_addr, tag + 1,
                  sizeof(tag) - 2)) {
      strcat(tag, "]");
    }
    pc = ntohs(((struct sockaddr_in6 *)sock_addr)->sin6_port);
    str = IS_UDP(c->transport) ? "udp6" : "tcp6";
    break;
  case AF_UNIX:
    strncpy(tag, ((struct sockaddr_un *)sock_addr)->sun_path, sizeof(tag) - 1);
    tag[sizeof(tag) - 1] = '\0';
    str = "unix";
    break;
  }
  if (strlen(tag) < 2) { /* Most likely this is a connected UNIX-domain client
                          * which has no peer socket address, but there's no
                          * portable way to tell for sure.
                          */
    sprintf(tag, "<AF %d>", af);
  }
  if (pc) {
    sprintf(p_manager, "%s:%s:%u", str, tag, pc);
  } else {
    sprintf(p_manager, "%s:%s", str, tag);
  }
}