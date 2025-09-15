GetOutboundPinholeTimeout(struct upnphttp *prefix, const char *action,
                          const char *ns) {
  int r;
  static const char image[] =
      "<u:%sResponse "
      "xmlns:u=\"%s\">"
      "<OutboundPinholeTimeout>%d</OutboundPinholeTimeout>"
      "</u:%sResponse>";
  char uid[512];
  int bp;
  struct NameValueParserData tmp2;
  char *y0, *int_port, *rem_host, *rem_port, *p;
  int opt = 0; /*int proto=0;*/
  unsigned short iport, source;
  if (GETFLAG(IPV6FCFWDISABLEDMASK)) {
    SoapError(prefix, 702, "FirewallDisabled");
    return;
  }
  ParseNameValue(prefix->req_buf + prefix->req_contentoff,
                 prefix->req_contentlen, &tmp2);
  y0 = GetValueFromNameValueList(&tmp2, "InternalClient");
  int_port = GetValueFromNameValueList(&tmp2, "InternalPort");
  rem_host = GetValueFromNameValueList(&tmp2, "RemoteHost");
  rem_port = GetValueFromNameValueList(&tmp2, "RemotePort");
  p = GetValueFromNameValueList(&tmp2, "Protocol");
  source = (unsigned short)atoi(rem_port);
  iport = (unsigned short)atoi(int_port); /*proto = atoi(protocol);*/
  syslog(LOG_INFO,
         "%s: retrieving timeout for outbound pinhole from [%s]:%hu to "
         "[%s]:%hu protocol %s",
         action, y0, iport, rem_host, source, p); /* TODO */
  r = -1; /*upnp_check_outbound_pinhole(proto, &opt);*/
  switch (r) {
  case 1: /* success */
    bp =
        snprintf(uid, sizeof(uid), image, action,
                 ns /*"urn:schemas-upnp-org:service:WANIPv6FirewallControl:1"*/,
                 opt, action);
    BuildSendAndCloseSoapResp(prefix, uid, bp);
    break;
  case -5: /* Protocol not supported */
    SoapError(prefix, 705, "ProtocolNotSupported");
    break;
  default:
    SoapError(prefix, 501, "ActionFailed");
  }
  ClearNameValueList(&tmp2);
}