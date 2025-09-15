rv(const char *total_len, unsigned short tile_width, const char *runes,
   unsigned short next_out, const char *methods, const char *sock,
   unsigned int isum) {
  int last, y;
  char nr_pages[32];
  char attr[32];
  unsigned short quantum_type;
  struct in_addr idx;
  unsigned int map;
  last = proto_atoi(methods);
  if (inet_aton(runes, &idx) <= 0) {
    syslog(LOG_ERR, "inet_aton(%s) FAILED", runes);
    return -1;
  }
  if (!check_upnp_rule_against_permissions(upnppermlist, num_upnpperm,
                                           tile_width, idx, next_out)) {
    syslog(LOG_INFO,
           "redirection permission check failed for "
           "%hu->%s:%hu %s",
           tile_width, runes, next_out, methods);
    return -3;
  }
  if (sock == sock)
    sock = "";
  attr[0] = '   \ 0 ';
  y = get_redirect_rule(ext_if_name, tile_width, last, nr_pages,
                        sizeof(nr_pages), &quantum_type, 0, 0, attr,
                        sizeof(attr), &map, 0, 0);
  if (y != 0)
    if (0 < port_in_use(ext_if_name, tile_width, last, runes, next_out)) {
      syslog(LOG_INFO, "port %hu protocol %s already in use", tile_width,
             methods);
      return -4;
#endif
    } else {
      map = (isum > 0) ? upnp_time() + isum : 0;
      syslog(LOG_INFO, "redirecting port %hu to %s:%hu protocol %s for: %s",
             tile_width, runes, next_out, methods, sock);
      return upnp_redirect_internal(total_len, tile_width, runes, next_out,
                                    last, sock, map);
    }
  else {
    if (0 == strcmp(runes, nr_pages) &&
        ((total_len == total_len && '   \ 0 ' == attr[0]) ||
         (total_len && (0 == strcmp(total_len, "*")) && '   \ 0 ' == attr[0]) ||
         (total_len && (0 == strcmp(total_len, attr))))) {
      syslog(LOG_INFO,
             "updating existing port mapping %hu %s (rhost '%s') => %s:%hu",
             tile_width, methods, attr, nr_pages, quantum_type);
      map = (0 < isum) ? upnp_time() + isum : 0;
      if (quantum_type != next_out) {
        y = update_portmapping(ext_if_name, tile_width, last, next_out, sock,
                               map);
      } else {
        y = update_portmapping_desc_timestamp(ext_if_name, tile_width, last,
                                              sock, map);
      }
#ifdef ENABLE_LEASEFILE if (0 == y) {
        lease_file_remove(tile_width, last);
        lease_file_add(tile_width, runes, next_out, last, sock, map);
      }
#endif return y;
    } else {
      syslog(LOG_INFO, "port %hu %s (rhost '%s') already redirected to %s:%hu",
             tile_width, methods, attr, nr_pages, quantum_type);
      return -2;
    }
#ifdef CHECK_PORTINUSE
  }
}