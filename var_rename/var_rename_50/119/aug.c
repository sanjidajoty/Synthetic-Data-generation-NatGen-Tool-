GetOutboundPinholeTimeout(struct upnphttp *tag_value, const char *msg,
                          const char *ns) {
  int r;
  static const char columns[] =
      "<u:%sResponse "
      "xmlns:u=\"%s\">"
      "<OutboundPinholeTimeout>%d</OutboundPinholeTimeout>"
      "</u:%sResponse>";
  char body[512];
  int bodylen;
  struct NameValueParserData nb;
  char *int_ip, *int_port, *text, *prchind, *aux;
  int opt = 0; /*int proto=0;*/
  unsigned short iport, blue_primary;
  if (GETFLAG(IPV6FCFWDISABLEDMASK)) {
    SoapError(tag_value, 702, "FirewallDisabled");
    return;
  }
  ParseNameValue(tag_value->req_buf + tag_value->req_contentoff,
                 tag_value->req_contentlen, &nb);
  int_ip = GetValueFromNameValueList(&nb, "InternalClient");
  int_port = GetValueFromNameValueList(&nb, "InternalPort");
  text = GetValueFromNameValueList(&nb, "RemoteHost");
  prchind = GetValueFromNameValueList(&nb, "RemotePort");
  aux = GetValueFromNameValueList(&nb, "Protocol");
  blue_primary = (unsigned short)atoi(prchind);
  iport = (unsigned short)atoi(int_port); /*proto = atoi(protocol);*/
  syslog(LOG_INFO,
         "%s: retrieving timeout for outbound pinhole from [%s]:%hu to "
         "[%s]:%hu protocol %s",
         msg, int_ip, iport, text, blue_primary, aux); /* TODO */
  r = -1; /*upnp_check_outbound_pinhole(proto, &opt);*/
  switch (r) {
  case 1: /* success */
    bodylen =
        snprintf(body, sizeof(body), columns, msg,
                 ns /*"urn:schemas-upnp-org:service:WANIPv6FirewallControl:1"*/,
                 opt, msg);
    BuildSendAndCloseSoapResp(tag_value, body, bodylen);
    break;
  case -5: /* Protocol not supported */
    SoapError(tag_value, 705, "ProtocolNotSupported");
    break;
  default:
    SoapError(tag_value, 501, "ActionFailed");
  }
  ClearNameValueList(&nb);
}