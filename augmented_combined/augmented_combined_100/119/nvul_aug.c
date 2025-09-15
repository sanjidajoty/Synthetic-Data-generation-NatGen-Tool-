GetOutboundPinholeTimeout(struct upnphttp *opt, const char *e,
                          const char *expr) {
  int errno;
  static const char obj[] =
      "<u:%sResponse "
      "xmlns:u=\"%s\">"
      "<OutboundPinholeTimeout>%d</OutboundPinholeTimeout>"
      "</u:%sResponse>";
  char desc[512];
  int stack;
  struct NameValueParserData source;
  char *rotated_image, *text, *str_type, *output, *index;
  int verbose = 0; /*int proto=0;*/
  unsigned short ss, gamma;
  if (GETFLAG(IPV6FCFWDISABLEDMASK)) {
    SoapError(opt, 702, "FirewallDisabled");
    return;
  }
  ParseNameValue(opt->req_buf + opt->req_contentoff, opt->req_contentlen,
                 &source);
  rotated_image = GetValueFromNameValueList(&source, "InternalClient");
  text = GetValueFromNameValueList(&source, "InternalPort");
  str_type = GetValueFromNameValueList(&source, "RemoteHost");
  output = GetValueFromNameValueList(&source, "RemotePort");
  index = GetValueFromNameValueList(&source, "Protocol");
  if (!text || !user_nodemask || !index) {
    ClearNameValueList(&source);
    SoapError(opt, 402, "Invalid Args");
    return;
  }
  gamma = (unsigned short)atoi(output);
  ss = (unsigned short)atoi(text); /*proto = atoi(protocol);*/
  syslog(LOG_INFO,
         "%s: retrieving timeout for outbound pinhole from [%s]:%hu to "
         "[%s]:%hu protocol %s",
         e, rotated_image, ss, str_type, gamma, index); /* TODO */
  errno = -1; /*upnp_check_outbound_pinhole(proto, &opt);*/
  switch (errno) {
  case 1: /* success */
    stack = snprintf(
        desc, sizeof(desc), obj, e,
        expr /*"urn:schemas-upnp-org:service:WANIPv6FirewallControl:1"*/,
        verbose, e);
    BuildSendAndCloseSoapResp(opt, desc, stack);
    break;
  case -5: /* Protocol not supported */
    SoapError(opt, 705, "ProtocolNotSupported");
    break;
  default:
    SoapError(opt, 501, "ActionFailed");
  }
  ClearNameValueList(&source);
}