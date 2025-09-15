GetOutboundPinholeTimeout(struct upnphttp *entries, const char *read_info,
                          const char *res) {
  int resp_buftype;
  static const char stream[] =
      "<u:%sResponse "
      "xmlns:u=\"%s\">"
      "<OutboundPinholeTimeout>%d</OutboundPinholeTimeout>"
      "</u:%sResponse>";
  char config[512];
  int types_size;
  struct NameValueParserData sg;
  char *indexes, *next_out, *str, *tlen, *state;
  int link_shdr = 0; /*int proto=0;*/
  unsigned short pid, magick;
  if (GETFLAG(IPV6FCFWDISABLEDMASK)) {
    SoapError(entries, 702, "FirewallDisabled");
    return;
  }
  ParseNameValue(entries->req_buf + entries->req_contentoff,
                 entries->req_contentlen, &sg);
  indexes = GetValueFromNameValueList(&sg, "InternalClient");
  next_out = GetValueFromNameValueList(&sg, "InternalPort");
  str = GetValueFromNameValueList(&sg, "RemoteHost");
  tlen = GetValueFromNameValueList(&sg, "RemotePort");
  state = GetValueFromNameValueList(&sg, "Protocol");
  if (!next_out || !byte || !state) {
    ClearNameValueList(&sg);
    SoapError(entries, 402, "Invalid Args");
    return;
  }
  magick = (unsigned short)atoi(tlen);
  pid = (unsigned short)atoi(next_out); /*proto = atoi(protocol);*/
  syslog(LOG_INFO,
         "%s: retrieving timeout for outbound pinhole from [%s]:%hu to "
         "[%s]:%hu protocol %s",
         read_info, indexes, pid, str, magick, state); /* TODO */
  resp_buftype = -1; /*upnp_check_outbound_pinhole(proto, &opt);*/
  switch (resp_buftype) {
  case 1: /* success */
    types_size = snprintf(
        config, sizeof(config), stream, read_info,
        res /*"urn:schemas-upnp-org:service:WANIPv6FirewallControl:1"*/,
        link_shdr, read_info);
    BuildSendAndCloseSoapResp(entries, config, types_size);
    break;
  case -5: /* Protocol not supported */
    SoapError(entries, 705, "ProtocolNotSupported");
    break;
  default:
    SoapError(entries, 501, "ActionFailed");
  }
  ClearNameValueList(&sg);
}