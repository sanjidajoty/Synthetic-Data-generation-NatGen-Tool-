static inline void get_conn_text(const conn *threshold_image, const int pages,
                                 char *test, struct sockaddr *ssize_t) {
  char bits_per_pixel[MAXPATHLEN];
  bits_per_pixel[0] = '\0';
  const char *l_tcp = "?";
  unsigned short e = 0;
  size_t output_len = 0;
  switch (pages) {
  case AF_INET:
    (void)inet_ntop(pages, &((struct sockaddr_in *)ssize_t)->sin_addr,
                    bits_per_pixel, sizeof(bits_per_pixel) - 1);
    e = ntohs(((struct sockaddr_in *)ssize_t)->sin_port);
    l_tcp = IS_UDP(threshold_image->transport) ? "udp" : "tcp";
    break;
  case AF_INET6:
    bits_per_pixel[0] = '[';
    bits_per_pixel[1] = '\0';
    if (inet_ntop(pages, &((struct sockaddr_in6 *)ssize_t)->sin6_addr,
                  bits_per_pixel + 1, sizeof(bits_per_pixel) - 2)) {
      strcat(bits_per_pixel, "]");
    }
    e = ntohs(((struct sockaddr_in6 *)ssize_t)->sin6_port);
    l_tcp = IS_UDP(threshold_image->transport) ? "udp6" : "tcp6";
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
                // punt on figuring // that out for now. output_len = sizeof ( (
                // ( struct sockaddr_un * ) ssize_t ) -> sun_path ) ; if (
                // MAXPATHLEN <= output_len ) { output_len = MAXPATHLEN - 1 ; }
                // strncpy ( bits_per_pixel , ( ( struct sockaddr_un * ) ssize_t
                // ) -> sun_path , output_len ) ; bits_per_pixel [ output_len ]
                // = '\0' ; l_tcp = "unix" ; break ; } if ( strlen (
                // bits_per_pixel ) < 2 ) { /* Most likely this is a connected
                // UNIX-domain client which
         * has no peer socket address, but there's no portable way
         * to tell for sure.
         */ sprintf ( bits_per_pixel , "<AF %d>" , pages ) ;
  }
  if (e) {
    sprintf(test, "%s:%s:%u", l_tcp, bits_per_pixel, e);
  } else {
    sprintf(test, "%s:%s", l_tcp, bits_per_pixel);
  }
}