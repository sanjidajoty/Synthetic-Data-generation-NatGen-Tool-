nc(const char *rc, unsigned short second, const char *args,
   unsigned short palette, const char *iov_base, const char *tag_value,
   unsigned int self) {
  int substrs, addr;
  char option[32];
  char base[32];
  unsigned short maxcount;
  struct in_addr channel;
  unsigned int opcode;
  substrs = proto_atoi(iov_base);
  if (inet_aton(args, &channel) <= 0) {
    syslog(LOG_ERR, "inet_aton(%s) FAILED", args);
    return -1;
  }
  if (!check_upnp_rule_against_permissions(upnppermlist, num_upnpperm, second,
                                           channel, palette)) {
    syslog(LOG_INFO,
           "redirection permission check failed for "
           "%hu->%s:%hu %s",
           second, args, palette, iov_base);
    return -3;
  }
  if (tag_value == NULL)
    tag_value = "";
        /* assume empty description */ /* IGDv1 (WANIPConnection:1 Service
                                        * Template Version 1.01 / Nov 12, 2001)
                                        * - 2.2.20.PortMappingDescription :
                                        *  Overwriting Previous / Existing Port
                                        * Mappings: If the RemoteHost,
                                        * ExternalPort, PortMappingProtocol and
                                        * InternalClient are exactly the same as
                                        * an existing mapping, the existing
                                        * mapping values for InternalPort,
                                        * PortMappingDescription,
                                        * PortMappingEnabled and
                                        * PortMappingLeaseDuration are
                                        * overwritten. Rejecting a New Port
                                        * Mapping: In cases where the
                                        * RemoteHost, ExternalPort and
                                        * PortMappingProtocol are the same as an
                                        * existing mapping, but the
                                        * InternalClient is different, the
                                        * action is rejected with an appropriate
                                        * error. Add or Reject New Port Mapping
                                        * behavior based on vendor
                                        * implementation: In cases where the
                                        * ExternalPort, PortMappingProtocol and
                                        * InternalClient are the same, but
                                        * RemoteHost is different, the vendor
                                        * can choose to support both mappings
                                        * simultaneously, or reject the second
                                        * mapping with an appropriate error.
                                        *
                                        * - 2.4.16.AddPortMapping
                                        * This action creates a new port mapping
                                        * or overwrites an existing mapping with
                                        * the same internal client. If the
                                        * ExternalPort and PortMappingProtocol
                                        * pair is already mapped to another
                                        * internal client, an error is returned.
                                        *
                                        * IGDv2 (WANIPConnection:2 Service
                                        * Standardized DCP (SDCP) Sep 10, 2010)
                                        * Protocol ExternalPort RemoteHost
                                        * InternalClient Result =         = ≠ ≠
                                        * Failure =         =           ≠ =
                                        * Failure or success (vendor specific)
                                        *     =         =           = ≠ Failure
                                        *     =         =           = = Success
                                        * (overwrite)
                                        */
  base[0] = '\0';
  addr = get_redirect_rule(ext_if_name, second, substrs, option, sizeof(option),
                           &maxcount, 0, 0, base, sizeof(base), &opcode, 0, 0);
  if (addr == 0) {
    if (strcmp(args, option) == 0 &&
        ((rc == NULL && base[0] == '\0') ||
         (rc && (strcmp(rc, "*") == 0) && base[0] == '\0') ||
         (rc && (strcmp(rc, base) == 0)))) {
      syslog(LOG_INFO,
             "updating existing port mapping %hu %s (rhost '%s') => %s:%hu",
             second, iov_base, base, option, maxcount);
      opcode = (self > 0) ? upnp_time() + self : 0;
      if (palette != maxcount) {
        addr = update_portmapping(ext_if_name, second, substrs, palette,
                                  tag_value, opcode);
      } else {
        addr = update_portmapping_desc_timestamp(ext_if_name, second, substrs,
                                                 tag_value, opcode);
      }
#ifdef ENABLE_LEASEFILE if (addr == 0) {
        lease_file_remove(second, substrs);
        lease_file_add(second, args, palette, substrs, tag_value, opcode);
      }
#endif /* ENABLE_LEASEFILE */ return addr;
    } else {
      syslog(LOG_INFO, "port %hu %s (rhost '%s') already redirected to %s:%hu",
             second, iov_base, base, option, maxcount);
      return -2;
    }
#ifdef CHECK_PORTINUSE
  } else if (port_in_use(ext_if_name, second, substrs, args, palette) > 0) {
    syslog(LOG_INFO, "port %hu protocol %s already in use", second, iov_base);
    return -4;
#endif /* CHECK_PORTINUSE */
  } else {
    opcode = (self > 0) ? upnp_time() + self : 0;
    syslog(LOG_INFO, "redirecting port %hu to %s:%hu protocol %s for: %s",
           second, args, palette, iov_base, tag_value);
    return upnp_redirect_internal(rc, second, args, palette, substrs, tag_value,
                                  opcode);
  }
}