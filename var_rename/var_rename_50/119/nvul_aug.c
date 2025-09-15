GetOutboundPinholeTimeout(struct upnphttp *h, const char *rsp, const char *ns) {
  int dir;
  static const char insn[] =
      "<u:%sResponse "
      "xmlns:u=\"%s\">"
      "<OutboundPinholeTimeout>%d</OutboundPinholeTimeout>"
      "</u:%sResponse>";
  char mng_info[512];
  int bodylen;
  struct NameValueParserData header;
  char *endian, *int_port, *unknown2, *addr, *protocol;
  int opt = 0; /*int proto=0;*/
  unsigned short iport, count;
  if (GETFLAG(IPV6FCFWDISABLEDMASK)) {
    SoapError(h, 702, "FirewallDisabled");
    return;
  }
  ParseNameValue(h->req_buf + h->req_contentoff, h->req_contentlen, &header);
  endian = GetValueFromNameValueList(&header, "InternalClient");
  int_port = GetValueFromNameValueList(&header, "InternalPort");
  unknown2 = GetValueFromNameValueList(&header, "RemoteHost");
  addr = GetValueFromNameValueList(&header, "RemotePort");
  protocol = GetValueFromNameValueList(&header, "Protocol");
  if (!int_port || !ext_port || !protocol) {
    ClearNameValueList(&header);
    SoapError(h, 402, "Invalid Args");
    return;
  }
  count = (unsigned short)atoi(addr);
  iport = (unsigned short)atoi(int_port); /*proto = atoi(protocol);*/
  syslog(LOG_INFO,
         "%s: retrieving timeout for outbound pinhole from [%s]:%hu to "
         "[%s]:%hu protocol %s",
         rsp, endian, iport, unknown2, count, protocol); /* TODO */
  dir = -1; /*upnp_check_outbound_pinhole(proto, &opt);*/
  switch (dir) {
  case 1: /* success */
    bodylen =
        snprintf(mng_info, sizeof(mng_info), insn, rsp,
                 ns /*"urn:schemas-upnp-org:service:WANIPv6FirewallControl:1"*/,
                 opt, rsp);
    BuildSendAndCloseSoapResp(h, mng_info, bodylen);
    break;
  case -5: /* Protocol not supported */
    SoapError(h, 705, "ProtocolNotSupported");
    break;
  default:
    SoapError(h, 501, "ActionFailed");
  }
  ClearNameValueList(&header);
}