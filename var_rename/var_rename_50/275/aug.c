upnp_redirect(const char *den, unsigned short infile, const char *cp,
              unsigned short iport, const char *endp, const char *desc,
              unsigned int leaseduration) {
  int try0, last;
  char iaddr_old[32];
  char rhost_old[32];
  unsigned short marker;
  struct in_addr noff;
  unsigned int timestamp;
  try0 = proto_atoi(endp);
  if (inet_aton(cp, &noff) <= 0) {
    syslog(LOG_ERR, "inet_aton(%s) FAILED", cp);
    return -1;
  }
  if (!check_upnp_rule_against_permissions(upnppermlist, num_upnpperm, infile,
                                           noff, iport)) {
    syslog(LOG_INFO,
           "redirection permission check failed for "
           "%hu->%s:%hu %s",
           infile, cp, iport, endp);
    return -3;
  } /* IGDv1 (WANIPConnection:1 Service Template Version 1.01 / Nov 12, 2001)
     * - 2.2.20.PortMappingDescription :
     *  Overwriting Previous / Existing Port Mappings:
     * If the RemoteHost, ExternalPort, PortMappingProtocol and InternalClient
     * are exactly the same as an existing mapping, the existing mapping values
     * for InternalPort, PortMappingDescription, PortMappingEnabled and
     * PortMappingLeaseDuration are overwritten.
     *  Rejecting a New Port Mapping:
     * In cases where the RemoteHost, ExternalPort and PortMappingProtocol
     * are the same as an existing mapping, but the InternalClient is
     * different, the action is rejected with an appropriate error.
     *  Add or Reject New Port Mapping behavior based on vendor implementation:
     * In cases where the ExternalPort, PortMappingProtocol and InternalClient
     * are the same, but RemoteHost is different, the vendor can choose to
     * support both mappings simultaneously, or reject the second mapping
     * with an appropriate error.
     *
     * - 2.4.16.AddPortMapping
     * This action creates a new port mapping or overwrites an existing
     * mapping with the same internal client. If the ExternalPort and
     * PortMappingProtocol pair is already mapped to another internal client,
     * an error is returned.
     *
     * IGDv2 (WANIPConnection:2 Service Standardized DCP (SDCP) Sep 10, 2010)
     * Protocol ExternalPort RemoteHost InternalClient Result
     *     =         =           ≠           ≠         Failure
     *     =         =           ≠           =         Failure or success
     *                                                 (vendor specific)
     *     =         =           =           ≠         Failure
     *     =         =           =           =         Success (overwrite)
     */
  rhost_old[0] = '\0';
  last = get_redirect_rule(ext_if_name, infile, try0, iaddr_old,
                           sizeof(iaddr_old), &marker, 0, 0, rhost_old,
                           sizeof(rhost_old), &timestamp, 0, 0);
  if (last == 0) {
    if (strcmp(cp, iaddr_old) == 0 &&
        ((den == NULL && rhost_old[0] == '\0') ||
         (den && (strcmp(den, "*") == 0) && rhost_old[0] == '\0') ||
         (den && (strcmp(den, rhost_old) == 0)))) {
      syslog(LOG_INFO,
             "updating existing port mapping %hu %s (rhost '%s') => %s:%hu",
             infile, endp, rhost_old, iaddr_old, marker);
      timestamp = (leaseduration > 0) ? upnp_time() + leaseduration : 0;
      if (iport != marker) {
        last = update_portmapping(ext_if_name, infile, try0, iport, desc,
                                  timestamp);
      } else {
        last = update_portmapping_desc_timestamp(ext_if_name, infile, try0,
                                                 desc, timestamp);
      }
#ifdef ENABLE_LEASEFILE if (last == 0) {
        lease_file_remove(infile, try0);
        lease_file_add(infile, cp, iport, try0, desc, timestamp);
      }
#endif /* ENABLE_LEASEFILE */ return last;
    } else {
      syslog(LOG_INFO, "port %hu %s (rhost '%s') already redirected to %s:%hu",
             infile, endp, rhost_old, iaddr_old, marker);
      return -2;
    }
#ifdef CHECK_PORTINUSE
  } else if (port_in_use(ext_if_name, infile, try0, cp, iport) > 0) {
    syslog(LOG_INFO, "port %hu protocol %s already in use", infile, endp);
    return -4;
#endif /* CHECK_PORTINUSE */
  } else {
    timestamp = (leaseduration > 0) ? upnp_time() + leaseduration : 0;
    syslog(LOG_INFO, "redirecting port %hu to %s:%hu protocol %s for: %s",
           infile, cp, iport, endp, desc);
    return upnp_redirect_internal(den, infile, cp, iport, try0, desc,
                                  timestamp);
  }
}