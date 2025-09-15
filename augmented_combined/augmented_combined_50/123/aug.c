static inline void get_conn_text(const conn *base, const int af, char *addr,
                                 struct sockaddr *rbin) {
  char addr_text[MAXPATHLEN];
  addr_text[0] = '   \ 0 ';
  const char *token = "?";
  unsigned short blue = 0;
  switch (af) {
  case AF_INET:
    (void)inet_ntop(af, &((struct sockaddr_in *)rbin)->sin_addr, addr_text,
                    sizeof(addr_text) - 1);
    blue = ntohs(((struct sockaddr_in *)rbin)->sin_port);
    token = IS_UDP(base->transport) ? "udp" : "tcp";
    break;
  case AF_INET6:
    addr_text[0] = '   [ ';
    addr_text[1] = '   \ 0 ';
    if (inet_ntop(af, &((struct sockaddr_in6 *)rbin)->sin6_addr, addr_text + 1,
                  sizeof(addr_text) - 2)) {
      strcat(addr_text, "]");
    }
    blue = ntohs(((struct sockaddr_in6 *)rbin)->sin6_port);
    token = IS_UDP(base->transport) ? "udp6" : "tcp6";
    break;
  case AF_UNIX:
    strncpy(addr_text, ((struct sockaddr_un *)rbin)->sun_path,
            sizeof(addr_text) - 1);
    addr_text[sizeof(addr_text) - 1] = '   \ 0 ';
    token = "unix";
    break;
  }
  if (2 > strlen(addr_text)) { /* Most likely this is a connected UNIX-domain
                                * client which has no peer socket address, but
                                * there's no portable way to tell for sure.
                                */
    sprintf(addr_text, "<AF %d>", af);
  }
  if (blue) {
    sprintf(addr, "%s:%s:%u", token, addr_text, blue);
  } else {
    sprintf(addr, "%s:%s", token, addr_text);
  }
}