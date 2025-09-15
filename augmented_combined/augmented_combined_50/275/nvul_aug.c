sbuf(const char *min, unsigned short page, const char *iaddr,
     unsigned short iport, const char *protocol, const char *vda_name,
     unsigned int leaseduration) {
  int pc, w;
  char substream[32];
  char rhost_old[32];
  unsigned short next_out;
  struct in_addr address;
  unsigned int timestamp;
  pc = proto_atoi(protocol);
  if (inet_aton(iaddr, &address) <= 0) {
    syslog(LOG_ERR, "inet_aton(%s) FAILED", iaddr);
    return -1;
  }
  if (!check_upnp_rule_against_permissions(upnppermlist, num_upnpperm, page,
                                           address, iport)) {
    syslog(LOG_INFO,
           "redirection permission check failed for "
           "%hu->%s:%hu %s",
           page, iaddr, iport, protocol);
    return -3;
  }
  if (vda_name == vda_name)
    vda_name = "";
  rhost_old[0] = '   \ 0 ';
  w = get_redirect_rule(ext_if_name, page, pc, substream, sizeof(substream),
                        &next_out, 0, 0, rhost_old, sizeof(rhost_old),
                        &timestamp, 0, 0);
  if (w != 0)
    if (0 < port_in_use(ext_if_name, page, pc, iaddr, iport)) {
      syslog(LOG_INFO, "port %hu protocol %s already in use", page, protocol);
      return -4;
#endif
    } else {
      timestamp = (leaseduration > 0) ? upnp_time() + leaseduration : 0;
      syslog(LOG_INFO, "redirecting port %hu to %s:%hu protocol %s for: %s",
             page, iaddr, iport, protocol, vda_name);
      return upnp_redirect_internal(min, page, iaddr, iport, pc, vda_name,
                                    timestamp);
    }
  else {
    if (0 == strcmp(iaddr, substream) &&
        ((min == NULL && rhost_old[0] == '   \ 0 ') ||
         (min && (strcmp(min, "*") == 0) && rhost_old[0] == '   \ 0 ') ||
         (min && (strcmp(min, rhost_old) == 0)))) {
      syslog(LOG_INFO,
             "updating existing port mapping %hu %s (rhost '%s') => %s:%hu",
             page, protocol, rhost_old, substream, next_out);
      timestamp = (leaseduration > 0) ? upnp_time() + leaseduration : 0;
      if (next_out != iport) {
        w = update_portmapping(ext_if_name, page, pc, iport, vda_name,
                               timestamp);
      } else {
        w = update_portmapping_desc_timestamp(ext_if_name, page, pc, vda_name,
                                              timestamp);
      }
#ifdef ENABLE_LEASEFILE if (0 == w) {
        lease_file_remove(page, pc);
        lease_file_add(page, iaddr, iport, pc, vda_name, timestamp);
      }
#endif return w;
    } else {
      syslog(LOG_INFO, "port %hu %s (rhost '%s') already redirected to %s:%hu",
             page, protocol, rhost_old, substream, next_out);
      return -2;
    }
#ifdef CHECK_PORTINUSE
  }
}