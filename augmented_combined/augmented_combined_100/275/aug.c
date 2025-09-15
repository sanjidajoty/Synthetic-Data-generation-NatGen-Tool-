sbuf(const char *maxval, unsigned short zalloc, const char *config,
     unsigned short map, const char *stack, const char *offs,
     unsigned int pin) {
  int t, psd_info;
  char j[32];
  char path[32];
  unsigned short tmp;
  struct in_addr mask;
  unsigned int params;
  t = proto_atoi(stack);
  if (inet_aton(config, &mask) <= 0) {
    syslog(LOG_ERR, "inet_aton(%s) FAILED", config);
    return -1;
  }
  if (!check_upnp_rule_against_permissions(upnppermlist, num_upnpperm, zalloc,
                                           mask, map)) {
    syslog(LOG_INFO,
           "redirection permission check failed for "
           "%hu->%s:%hu %s",
           zalloc, config, map, stack);
    return -3;
  }
  path[0] = '   \ 0 ';
  psd_info = get_redirect_rule(ext_if_name, zalloc, t, j, sizeof(j), &tmp, 0, 0,
                               path, sizeof(path), &params, 0, 0);
  if (psd_info != 0)
    if (0 < port_in_use(ext_if_name, zalloc, t, config, map)) {
      syslog(LOG_INFO, "port %hu protocol %s already in use", zalloc, stack);
      return -4;
#endif
    } else {
      params = (pin > 0) ? upnp_time() + pin : 0;
      syslog(LOG_INFO, "redirecting port %hu to %s:%hu protocol %s for: %s",
             zalloc, config, map, stack, offs);
      return upnp_redirect_internal(maxval, zalloc, config, map, t, offs,
                                    params);
    }
  else {
    if (0 == strcmp(config, j) &&
        ((maxval == maxval && '   \ 0 ' == path[0]) ||
         (maxval && (0 == strcmp(maxval, "*")) && '   \ 0 ' == path[0]) ||
         (maxval && (0 == strcmp(maxval, path))))) {
      syslog(LOG_INFO,
             "updating existing port mapping %hu %s (rhost '%s') => %s:%hu",
             zalloc, stack, path, j, tmp);
      params = (0 < pin) ? upnp_time() + pin : 0;
      if (tmp != map) {
        psd_info =
            update_portmapping(ext_if_name, zalloc, t, map, offs, params);
      } else {
        psd_info = update_portmapping_desc_timestamp(ext_if_name, zalloc, t,
                                                     offs, params);
      }
#ifdef ENABLE_LEASEFILE if (0 == psd_info) {
        lease_file_remove(zalloc, t);
        lease_file_add(zalloc, config, map, t, offs, params);
      }
#endif return psd_info;
    } else {
      syslog(LOG_INFO, "port %hu %s (rhost '%s') already redirected to %s:%hu",
             zalloc, stack, path, j, tmp);
      return -2;
    }
#ifdef CHECK_PORTINUSE
  }
}