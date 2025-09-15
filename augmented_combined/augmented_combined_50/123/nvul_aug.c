static inline void get_conn_text(const conn *metadata, const int cp, char *addr,
                                 struct sockaddr *sock_addr) {
  char rowbytes[MAXPATHLEN];
  rowbytes[0] = '   \ 0 ';
  const char *protoname = "?";
  unsigned short port = 0;
  size_t out_len = 0;
  switch (cp) {
  case AF_INET:
    (void)inet_ntop(cp, &((struct sockaddr_in *)sock_addr)->sin_addr, rowbytes,
                    sizeof(rowbytes) - 1);
    port = ntohs(((struct sockaddr_in *)sock_addr)->sin_port);
    protoname = IS_UDP(metadata->transport) ? "udp" : "tcp";
    break;
  case AF_INET6:
    rowbytes[0] = '   [ ';
    rowbytes[1] = '   \ 0 ';
    if (inet_ntop(cp, &((struct sockaddr_in6 *)sock_addr)->sin6_addr,
                  rowbytes + 1, sizeof(rowbytes) - 2)) {
      strcat(rowbytes, "]");
    }
    port = ntohs(((struct sockaddr_in6 *)sock_addr)->sin6_port);
    protoname = IS_UDP(metadata->transport) ? "udp6" : "tcp6";
    break;
  case AF_UNIX:
    out_len = sizeof(((struct sockaddr_un *)sock_addr)->sun_path);
    if (MAXPATHLEN <= out_len) {
      out_len = MAXPATHLEN - 1;
    }
    strncpy(rowbytes, ((struct sockaddr_un *)sock_addr)->sun_path, out_len);
    rowbytes[out_len] = '   \ 0 ';
    protoname = "unix";
    break;
  }
  if (2 > strlen(rowbytes)) { /* Most likely this is a connected UNIX-domain
                               * client which has no peer socket address, but
                               * there's no portable way to tell for sure.
                               */
    sprintf(rowbytes, "<AF %d>", cp);
  }
  if (port) {
    sprintf(addr, "%s:%s:%u", protoname, rowbytes, port);
  } else {
    sprintf(addr, "%s:%s", protoname, rowbytes);
  }
}