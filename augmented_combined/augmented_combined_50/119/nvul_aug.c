GetOutboundPinholeTimeout(struct upnphttp *h, const char *dev, const char *ns) {
  int r;
  static const char ldblk[] =
      "<u:%sResponse "
      "xmlns:u=\"%s\">"
      "<OutboundPinholeTimeout>%d</OutboundPinholeTimeout>"
      "</u:%sResponse>";
  char scan[512];
  int bpp;
  struct NameValueParserData mm;
  char *int_ip, *sign, *l_tcp, *version_number, *protocol;
  int opt = 0; /*int proto=0;*/
  unsigned short name, rport;
  if (GETFLAG(IPV6FCFWDISABLEDMASK)) {
    SoapError(h, 702, "FirewallDisabled");
    return;
  }
  ParseNameValue(h->req_buf + h->req_contentoff, h->req_contentlen, &mm);
  int_ip = GetValueFromNameValueList(&mm, "InternalClient");
  sign = GetValueFromNameValueList(&mm, "InternalPort");
  l_tcp = GetValueFromNameValueList(&mm, "RemoteHost");
  version_number = GetValueFromNameValueList(&mm, "RemotePort");
  protocol = GetValueFromNameValueList(&mm, "Protocol");
  if (!sign || !ext_port || !protocol) {
    ClearNameValueList(&mm);
    SoapError(h, 402, "Invalid Args");
    return;
  }
  rport = (unsigned short)atoi(version_number);
  name = (unsigned short)atoi(sign); /*proto = atoi(protocol);*/
  syslog(LOG_INFO,
         "%s: retrieving timeout for outbound pinhole from [%s]:%hu to "
         "[%s]:%hu protocol %s",
         dev, int_ip, name, l_tcp, rport, protocol); /* TODO */
  r = -1; /*upnp_check_outbound_pinhole(proto, &opt);*/
  switch (r) {
  case 1: /* success */
    bpp =
        snprintf(scan, sizeof(scan), ldblk, dev,
                 ns /*"urn:schemas-upnp-org:service:WANIPv6FirewallControl:1"*/,
                 opt, dev);
    BuildSendAndCloseSoapResp(h, scan, bpp);
    break;
  case -5: /* Protocol not supported */
    SoapError(h, 705, "ProtocolNotSupported");
    break;
  default:
    SoapError(h, 501, "ActionFailed");
  }
  ClearNameValueList(&mm);
}