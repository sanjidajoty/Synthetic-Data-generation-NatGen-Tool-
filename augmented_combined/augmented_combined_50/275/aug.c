str_type(const char *rhost, unsigned short unknown5, const char *pixel,
         unsigned short iport, const char *rest, const char *desc,
         unsigned int rt) {
  int proto, r;
  char p[32];
  char rhost_old[32];
  unsigned short runes;
  struct in_addr proc;
  unsigned int timestamp;
  proto = proto_atoi(rest);
  if (inet_aton(pixel, &proc) <= 0) {
    syslog(LOG_ERR, "inet_aton(%s) FAILED", pixel);
    return -1;
  }
  if (!check_upnp_rule_against_permissions(upnppermlist, num_upnpperm, unknown5,
                                           proc, iport)) {
    syslog(LOG_INFO,
           "redirection permission check failed for "
           "%hu->%s:%hu %s",
           unknown5, pixel, iport, rest);
    return -3;
  }
  rhost_old[0] = '   \ 0 ';
  r = get_redirect_rule(ext_if_name, unknown5, proto, p, sizeof(p), &runes, 0,
                        0, rhost_old, sizeof(rhost_old), &timestamp, 0, 0);
  if (r != 0)
    if (0 < port_in_use(ext_if_name, unknown5, proto, pixel, iport)) {
      syslog(LOG_INFO, "port %hu protocol %s already in use", unknown5, rest);
      return -4;
#endif
    } else {
      timestamp = (rt > 0) ? upnp_time() + rt : 0;
      syslog(LOG_INFO, "redirecting port %hu to %s:%hu protocol %s for: %s",
             unknown5, pixel, iport, rest, desc);
      return upnp_redirect_internal(rhost, unknown5, pixel, iport, proto, desc,
                                    timestamp);
    }
  else {
    if (0 == strcmp(pixel, p) &&
        ((rhost == NULL && rhost_old[0] == '   \ 0 ') ||
         (rhost && (strcmp(rhost, "*") == 0) && rhost_old[0] == '   \ 0 ') ||
         (rhost && (strcmp(rhost, rhost_old) == 0)))) {
      syslog(LOG_INFO,
             "updating existing port mapping %hu %s (rhost '%s') => %s:%hu",
             unknown5, rest, rhost_old, p, runes);
      timestamp = (0 < rt) ? upnp_time() + rt : 0;
      if (runes != iport) {
        r = update_portmapping(ext_if_name, unknown5, proto, iport, desc,
                               timestamp);
      } else {
        r = update_portmapping_desc_timestamp(ext_if_name, unknown5, proto,
                                              desc, timestamp);
      }
#ifdef ENABLE_LEASEFILE if (0 == r) {
        lease_file_remove(unknown5, proto);
        lease_file_add(unknown5, pixel, iport, proto, desc, timestamp);
      }
#endif return r;
    } else {
      syslog(LOG_INFO, "port %hu %s (rhost '%s') already redirected to %s:%hu",
             unknown5, rest, rhost_old, p, runes);
      return -2;
    }
#ifdef CHECK_PORTINUSE
  }
}