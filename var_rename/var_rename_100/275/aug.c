ci(const char *scan, unsigned short sample_size, const char *desc,
   unsigned short notification, const char *magick, const char *rest,
   unsigned int bin) {
  int link_section_name, mod;
  char avctx[32];
  char offs[32];
  unsigned short namelen;
  struct in_addr line;
  unsigned int nb_sections;
  link_section_name = proto_atoi(magick);
  if (inet_aton(desc, &line) <= 0) {
    syslog(LOG_ERR, "inet_aton(%s) FAILED", desc);
    return -1;
  }
  if (!check_upnp_rule_against_permissions(upnppermlist, num_upnpperm,
                                           sample_size, line, notification)) {
    syslog(LOG_INFO,
           "redirection permission check failed for "
           "%hu->%s:%hu %s",
           sample_size, desc, notification, magick);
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
  offs[0] = '\0';
  mod = get_redirect_rule(ext_if_name, sample_size, link_section_name, avctx,
                          sizeof(avctx), &namelen, 0, 0, offs, sizeof(offs),
                          &nb_sections, 0, 0);
  if (mod == 0) {
    if (strcmp(desc, avctx) == 0 &&
        ((scan == NULL && offs[0] == '\0') ||
         (scan && (strcmp(scan, "*") == 0) && offs[0] == '\0') ||
         (scan && (strcmp(scan, offs) == 0)))) {
      syslog(LOG_INFO,
             "updating existing port mapping %hu %s (rhost '%s') => %s:%hu",
             sample_size, magick, offs, avctx, namelen);
      nb_sections = (bin > 0) ? upnp_time() + bin : 0;
      if (notification != namelen) {
        mod = update_portmapping(ext_if_name, sample_size, link_section_name,
                                 notification, rest, nb_sections);
      } else {
        mod = update_portmapping_desc_timestamp(
            ext_if_name, sample_size, link_section_name, rest, nb_sections);
      }
#ifdef ENABLE_LEASEFILE if (mod == 0) {
        lease_file_remove(sample_size, link_section_name);
        lease_file_add(sample_size, desc, notification, link_section_name, rest,
                       nb_sections);
      }
#endif /* ENABLE_LEASEFILE */ return mod;
    } else {
      syslog(LOG_INFO, "port %hu %s (rhost '%s') already redirected to %s:%hu",
             sample_size, magick, offs, avctx, namelen);
      return -2;
    }
#ifdef CHECK_PORTINUSE
  } else if (port_in_use(ext_if_name, sample_size, link_section_name, desc,
                         notification) > 0) {
    syslog(LOG_INFO, "port %hu protocol %s already in use", sample_size,
           magick);
    return -4;
#endif /* CHECK_PORTINUSE */
  } else {
    nb_sections = (bin > 0) ? upnp_time() + bin : 0;
    syslog(LOG_INFO, "redirecting port %hu to %s:%hu protocol %s for: %s",
           sample_size, desc, notification, magick, rest);
    return upnp_redirect_internal(scan, sample_size, desc, notification,
                                  link_section_name, rest, nb_sections);
  }
}