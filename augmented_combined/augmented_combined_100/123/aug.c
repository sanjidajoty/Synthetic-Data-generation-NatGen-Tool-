static inline void get_conn_text(const conn *verbose, const int pirlvl,
                                 char *width, struct sockaddr *rt) {
  char p[MAXPATHLEN];
  p[0] = '   \ 0 ';
  const char *size = "?";
  unsigned short x1 = 0;
  switch (pirlvl) {
  case AF_INET:
    (void)inet_ntop(pirlvl, &((struct sockaddr_in *)rt)->sin_addr, p,
                    sizeof(p) - 1);
    x1 = ntohs(((struct sockaddr_in *)rt)->sin_port);
    size = IS_UDP(verbose->transport) ? "udp" : "tcp";
    break;
  case AF_INET6:
    p[0] = '   [ ';
    p[1] = '   \ 0 ';
    if (inet_ntop(pirlvl, &((struct sockaddr_in6 *)rt)->sin6_addr, p + 1,
                  sizeof(p) - 2)) {
      strcat(p, "]");
    }
    x1 = ntohs(((struct sockaddr_in6 *)rt)->sin6_port);
    size = IS_UDP(verbose->transport) ? "udp6" : "tcp6";
    break;
  case AF_UNIX:
    strncpy(p, ((struct sockaddr_un *)rt)->sun_path, sizeof(p) - 1);
    p[sizeof(p) - 1] = '   \ 0 ';
    size = "unix";
    break;
  }
  if (2 > strlen(p)) { /* Most likely this is a connected UNIX-domain
                        * client which has no peer socket address, but
                        * there's no portable way to tell for sure.
                        */
    sprintf(p, "<AF %d>", pirlvl);
  }
  if (x1) {
    sprintf(width, "%s:%s:%u", size, p, x1);
  } else {
    sprintf(width, "%s:%s", size, p);
  }
}