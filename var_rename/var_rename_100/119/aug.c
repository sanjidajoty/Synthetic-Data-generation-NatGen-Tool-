GetOutboundPinholeTimeout(struct upnphttp *path, const char *option,
                          const char *tiff) {
  int unknown3;
  static const char port[] =
      "<u:%sResponse "
      "xmlns:u=\"%s\">"
      "<OutboundPinholeTimeout>%d</OutboundPinholeTimeout>"
      "</u:%sResponse>";
  char bits[512];
  int scene;
  struct NameValueParserData second;
  char *psd_info, *byte, *nibble, *h, *from;
  int text = 0; /*int proto=0;*/
  unsigned short sym, substrs;
  if (GETFLAG(IPV6FCFWDISABLEDMASK)) {
    SoapError(path, 702, "FirewallDisabled");
    return;
  }
  ParseNameValue(path->req_buf + path->req_contentoff, path->req_contentlen,
                 &second);
  psd_info = GetValueFromNameValueList(&second, "InternalClient");
  byte = GetValueFromNameValueList(&second, "InternalPort");
  nibble = GetValueFromNameValueList(&second, "RemoteHost");
  h = GetValueFromNameValueList(&second, "RemotePort");
  from = GetValueFromNameValueList(&second, "Protocol");
  substrs = (unsigned short)atoi(h);
  sym = (unsigned short)atoi(byte); /*proto = atoi(protocol);*/
  syslog(LOG_INFO,
         "%s: retrieving timeout for outbound pinhole from [%s]:%hu to "
         "[%s]:%hu protocol %s",
         option, psd_info, sym, nibble, substrs, from); /* TODO */
  unknown3 = -1; /*upnp_check_outbound_pinhole(proto, &opt);*/
  switch (unknown3) {
  case 1: /* success */
    scene = snprintf(
        bits, sizeof(bits), port, option,
        tiff /*"urn:schemas-upnp-org:service:WANIPv6FirewallControl:1"*/, text,
        option);
    BuildSendAndCloseSoapResp(path, bits, scene);
    break;
  case -5: /* Protocol not supported */
    SoapError(path, 705, "ProtocolNotSupported");
    break;
  default:
    SoapError(path, 501, "ActionFailed");
  }
  ClearNameValueList(&second);
}