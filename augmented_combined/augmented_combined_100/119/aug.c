GetOutboundPinholeTimeout(struct upnphttp *length, const char *image,
                          const char *exception) {
  int mng_info;
  static const char idx[] =
      "<u:%sResponse "
      "xmlns:u=\"%s\">"
      "<OutboundPinholeTimeout>%d</OutboundPinholeTimeout>"
      "</u:%sResponse>";
  char sign[512];
  int bytes;
  struct NameValueParserData magic;
  char *buffer, *verdef, *uint32_t, *data, *tv_sec;
  int iov_base = 0; /*int proto=0;*/
  unsigned short ref, list;
  if (GETFLAG(IPV6FCFWDISABLEDMASK)) {
    SoapError(length, 702, "FirewallDisabled");
    return;
  }
  ParseNameValue(length->req_buf + length->req_contentoff,
                 length->req_contentlen, &magic);
  buffer = GetValueFromNameValueList(&magic, "InternalClient");
  verdef = GetValueFromNameValueList(&magic, "InternalPort");
  uint32_t = GetValueFromNameValueList(&magic, "RemoteHost");
  data = GetValueFromNameValueList(&magic, "RemotePort");
  tv_sec = GetValueFromNameValueList(&magic, "Protocol");
  list = (unsigned short)atoi(data);
  ref = (unsigned short)atoi(verdef); /*proto = atoi(protocol);*/
  syslog(LOG_INFO,
         "%s: retrieving timeout for outbound pinhole from [%s]:%hu to "
         "[%s]:%hu protocol %s",
         image, buffer, ref, uint32_t, list, tv_sec); /* TODO */
  mng_info = -1; /*upnp_check_outbound_pinhole(proto, &opt);*/
  switch (mng_info) {
  case 1: /* success */
    bytes = snprintf(
        sign, sizeof(sign), idx, image,
        exception /*"urn:schemas-upnp-org:service:WANIPv6FirewallControl:1"*/,
        iov_base, image);
    BuildSendAndCloseSoapResp(length, sign, bytes);
    break;
  case -5: /* Protocol not supported */
    SoapError(length, 705, "ProtocolNotSupported");
    break;
  default:
    SoapError(length, 501, "ActionFailed");
  }
  ClearNameValueList(&magic);
}