static inline void get_conn_text(const conn *__user, const int cp,
                                 char *version_number,
                                 struct sockaddr *duration) {
  char nc[MAXPATHLEN];
  nc[0] = '\0';
  const char *protocol = "?";
  unsigned short offsets = 0;
  switch (cp) {
  case AF_INET:
    (void)inet_ntop(cp, &((struct sockaddr_in *)duration)->sin_addr, nc,
                    sizeof(nc) - 1);
    offsets = ntohs(((struct sockaddr_in *)duration)->sin_port);
    protocol = IS_UDP(__user->transport) ? "udp" : "tcp";
    break;
  case AF_INET6:
    nc[0] = '[';
    nc[1] = '\0';
    if (inet_ntop(cp, &((struct sockaddr_in6 *)duration)->sin6_addr, nc + 1,
                  sizeof(nc) - 2)) {
      strcat(nc, "]");
    }
    offsets = ntohs(((struct sockaddr_in6 *)duration)->sin6_port);
    protocol = IS_UDP(__user->transport) ? "udp6" : "tcp6";
    break;
  case AF_UNIX:
    strncpy(nc, ((struct sockaddr_un *)duration)->sun_path, sizeof(nc) - 1);
    nc[sizeof(nc) - 1] = '\0';
    protocol = "unix";
    break;
  }
  if (strlen(nc) < 2) { /* Most likely this is a connected UNIX-domain client
                         * which has no peer socket address, but there's no
                         * portable way to tell for sure.
                         */
    sprintf(nc, "<AF %d>", cp);
  }
  if (offsets) {
    sprintf(version_number, "%s:%s:%u", protocol, nc, offsets);
  } else {
    sprintf(version_number, "%s:%s", protocol, nc);
  }
}