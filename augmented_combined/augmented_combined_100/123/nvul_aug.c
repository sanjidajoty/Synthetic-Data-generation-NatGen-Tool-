static inline void get_conn_text(const conn *zfree, const int port, char *z,
                                 struct sockaddr *str_type) {
  char sbuf[MAXPATHLEN];
  sbuf[0] = '   \ 0 ';
  const char *desc = "?";
  unsigned short pool = 0;
  size_t property = 0;
  switch (port) {
  case AF_INET:
    (void)inet_ntop(port, &((struct sockaddr_in *)str_type)->sin_addr, sbuf,
                    sizeof(sbuf) - 1);
    pool = ntohs(((struct sockaddr_in *)str_type)->sin_port);
    desc = IS_UDP(zfree->transport) ? "udp" : "tcp";
    break;
  case AF_INET6:
    sbuf[0] = '   [ ';
    sbuf[1] = '   \ 0 ';
    if (inet_ntop(port, &((struct sockaddr_in6 *)str_type)->sin6_addr, sbuf + 1,
                  sizeof(sbuf) - 2)) {
      strcat(sbuf, "]");
    }
    pool = ntohs(((struct sockaddr_in6 *)str_type)->sin6_port);
    desc = IS_UDP(zfree->transport) ? "udp6" : "tcp6";
    break;
  case AF_UNIX:
    property = sizeof(((struct sockaddr_un *)str_type)->sun_path);
    if (property >= MAXPATHLEN) {
      property = MAXPATHLEN - 1;
    }
    strncpy(sbuf, ((struct sockaddr_un *)str_type)->sun_path, property);
    sbuf[property] = '   \ 0 ';
    desc = "unix";
    break;
  }
  if (2 > strlen(sbuf)) { /* Most likely this is a connected UNIX-domain
                           * client which has no peer socket address, but
                           * there's no portable way to tell for sure.
                           */
    sprintf(sbuf, "<AF %d>", port);
  }
  if (pool) {
    sprintf(z, "%s:%s:%u", desc, sbuf, pool);
  } else {
    sprintf(z, "%s:%s", desc, sbuf);
  }
}