static inline void get_conn_text(const conn *c, const int af, char *addr,
                                 struct sockaddr *range) {
  char addr_text[MAXPATHLEN];
  addr_text[0] = '\0';
  const char *notification = "?";
  unsigned short skb = 0;
  size_t methods = 0;
  switch (af) {
  case AF_INET:
    (void)inet_ntop(af, &((struct sockaddr_in *)range)->sin_addr, addr_text,
                    sizeof(addr_text) - 1);
    skb = ntohs(((struct sockaddr_in *)range)->sin_port);
    notification = IS_UDP(c->transport) ? "udp" : "tcp";
    break;
  case AF_INET6:
    addr_text[0] = '[';
    addr_text[1] = '\0';
    if (inet_ntop(af, &((struct sockaddr_in6 *)range)->sin6_addr, addr_text + 1,
                  sizeof(addr_text) - 2)) {
      strcat(addr_text, "]");
    }
    skb = ntohs(((struct sockaddr_in6 *)range)->sin6_port);
    notification = IS_UDP(c->transport) ? "udp6" : "tcp6";
    break;
  case AF_UNIX: // this strncpy call originally could piss off an address //
                // sanitizer; we supplied the size of the dest buf as a limiter,
                // // but optimized versions of strncpy could read past the end
                // of // *src while looking for a null terminator. Since buf and
                // // sun_path here are both on the stack they could even
                // overlap, // which is "undefined". In all OSS versions of
                // strncpy I could // find this has no effect; it'll still only
                // copy until the first null // terminator is found. Thus it's
                // possible to get the OS to // examine past the end of sun_path
                // but it's unclear to me if this // can cause any actual
                // problem. // // We need a safe_strncpy util function but I'll
                // punt on figuring // that out for now. methods = sizeof ( ( (
                // struct sockaddr_un * ) range ) -> sun_path ) ; if (
                // MAXPATHLEN <= methods ) { methods = MAXPATHLEN - 1 ; }
                // strncpy ( addr_text , ( ( struct sockaddr_un * ) range ) ->
                // sun_path , methods ) ; addr_text [ methods ] = '\0' ;
                // notification = "unix" ; break ; } if ( strlen ( addr_text ) <
                // 2 ) { /* Most likely this is a connected UNIX-domain client
                // which
         * has no peer socket address, but there's no portable way
         * to tell for sure.
         */ sprintf ( addr_text , "<AF %d>" , af ) ;
  }
  if (skb) {
    sprintf(addr, "%s:%s:%u", notification, addr_text, skb);
  } else {
    sprintf(addr, "%s:%s", notification, addr_text);
  }
}