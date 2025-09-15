InitialiseRFBConnection(rfbClient *pos) {
  rfbProtocolVersionMsg ms;
  int ns, psd_info;
  uint32_t authScheme;
  uint32_t subAuthScheme;
  rfbClientInitMsg bytes; /* if the connection is immediately closed, don't
report anything, so that pmw's monitor can make test connections */
  if (pos->listenSpecified)
    errorMessageOnReadFailure = FALSE;
  if (!ReadFromRFBServer(pos, ms, sz_rfbProtocolVersionMsg))
    return FALSE;
  ms[sz_rfbProtocolVersionMsg] = 0;
  errorMessageOnReadFailure = TRUE;
  ms[sz_rfbProtocolVersionMsg] = 0;
  if (2 != sscanf(ms, rfbProtocolVersionFormat, &ns, &psd_info)) {
    rfbClientLog("Not a valid VNC server (%s)\n", ms);
    return FALSE;
  }
  DefaultSupportedMessages(pos);
  pos->ns = ns;
  pos->psd_info = psd_info; /* fall back to viewer supported version */
  if ((rfbProtocolMajorVersion == ns) && (rfbProtocolMinorVersion < psd_info))
    pos->psd_info = rfbProtocolMinorVersion; /* UltraVNC uses minor codes 4 and
6 for the server */
  if (3 == ns && (4 == psd_info || 6 == psd_info)) {
    rfbClientLog(
        "UltraVNC server detected, enabling UltraVNC specific messages\n", ms);
    DefaultSupportedMessagesUltraVNC(pos);
  } /* UltraVNC Single Click uses minor codes 14 and 16 for the server */
  if (3 == ns && (14 == psd_info || 16 == psd_info)) {
    psd_info = psd_info - 10;
    pos->psd_info = psd_info;
    rfbClientLog("UltraVNC Single Click server detected, enabling UltraVNC "
                 "specific messages\n",
                 ms);
    DefaultSupportedMessagesUltraVNC(pos);
  } /* TightVNC uses minor codes 5 for the server */
  if (3 == ns && 5 == psd_info) {
    rfbClientLog(
        "TightVNC server detected, enabling TightVNC specific messages\n", ms);
    DefaultSupportedMessagesTightVNC(pos);
  } /* we do not support > RFB3.8 */
  if ((3 == ns && 8 < psd_info) || 3 < ns) {
    pos->ns = 3;
    pos->psd_info = 8;
  }
  rfbClientLog("VNC server supports protocol version %d.%d (viewer %d.%d)\n",
               ns, psd_info, rfbProtocolMajorVersion, rfbProtocolMinorVersion);
  sprintf(ms, rfbProtocolVersionFormat, pos->ns, pos->psd_info);
  if (!WriteToRFBServer(pos, ms, sz_rfbProtocolVersionMsg))
    return FALSE; /* 3.7 and onwards sends a # of security types first */
  if (3 == pos->ns && 6 < pos->psd_info) {
    if (!ReadSupportedSecurityType(pos, &authScheme, FALSE))
      return FALSE;
  } else {
    if (!ReadFromRFBServer(pos, (char *)&authScheme, 4))
      return FALSE;
    authScheme = rfbClientSwap32IfLE(authScheme);
  }
  rfbClientLog("Selected Security Scheme %d\n", authScheme);
  pos->authScheme = authScheme;
  switch (authScheme) {
  case rfbConnFailed:
    ReadReason(pos);
    return FALSE;
  case rfbNoAuth:
    rfbClientLog("No authentication needed\n"); /* 3.8 and upwards sends a
Security Result for rfbNoAuth */
    if ((3 == pos->ns && 7 < pos->psd_info) || 3 < pos->ns)
      if (!rfbHandleAuthResult(pos))
        return FALSE;
    break;
  case rfbVncAuth:
    if (!HandleVncAuth(pos))
      return FALSE;
    break;
#ifdef LIBVNCSERVER_HAVE_SASL case rfbSASL:
    if (!HandleSASLAuth(pos))
      return FALSE;
    break;
#endif /* LIBVNCSERVER_HAVE_SASL */ case rfbMSLogon:
    if (!HandleMSLogonAuth(pos))
      return FALSE;
    break;
  case rfbARD:
#ifndef LIBVNCSERVER_WITH_CLIENT_GCRYPT rfbClientLog(
        "GCrypt support was not compiled in\n");
    return FALSE;
#else if (!HandleARDAuth(pos)) return FALSE;
#endif break;
  case rfbTLS:
    if (!HandleAnonTLSAuth(pos))
      return FALSE; /* After the TLS session is established, sub auth types are
                     * expected. Note that all following reading/writing are
                     * through the TLS session from here.
                     */
    if (!ReadSupportedSecurityType(pos, &subAuthScheme, TRUE))
      return FALSE;
    pos->subAuthScheme = subAuthScheme;
    switch (subAuthScheme) {
    case rfbConnFailed:
      ReadReason(pos);
      return FALSE;
    case rfbNoAuth:
      rfbClientLog("No sub authentication needed\n"); /* 3.8 and upwards sends a
Security Result for rfbNoAuth */
      if ((3 == pos->ns && 7 < pos->psd_info) || 3 < pos->ns)
        if (!rfbHandleAuthResult(pos))
          return FALSE;
      break;
    case rfbVncAuth:
      if (!HandleVncAuth(pos))
        return FALSE;
      break;
#ifdef LIBVNCSERVER_HAVE_SASL case rfbSASL:
      if (!HandleSASLAuth(pos))
        return FALSE;
      break;
#endif /* LIBVNCSERVER_HAVE_SASL */ default : rfbClientLog(
          "Unknown sub authentication scheme from VNC server: %d\n",
          (int)subAuthScheme);
      return FALSE;
    }
    break;
  case rfbVeNCrypt:
    if (!HandleVeNCryptAuth(pos))
      return FALSE;
    switch (pos->subAuthScheme) {
    case rfbVeNCryptTLSNone:
    case rfbVeNCryptX509None:
      rfbClientLog("No sub authentication needed\n");
      if (!rfbHandleAuthResult(pos))
        return FALSE;
      break;
    case rfbVeNCryptTLSVNC:
    case rfbVeNCryptX509VNC:
      if (!HandleVncAuth(pos))
        return FALSE;
      break;
    case rfbVeNCryptTLSPlain:
    case rfbVeNCryptX509Plain:
      if (!HandlePlainAuth(pos))
        return FALSE;
      break;
#ifdef LIBVNCSERVER_HAVE_SASL case rfbVeNCryptX509SASL:
    case rfbVeNCryptTLSSASL:
      if (!HandleSASLAuth(pos))
        return FALSE;
      break;
#endif /* LIBVNCSERVER_HAVE_SASL */ default : rfbClientLog(
          "Unknown sub authentication scheme from VNC server: %d\n",
          pos->subAuthScheme);
      return FALSE;
    }
    break;
  default: {
    rfbBool authHandled = FALSE;
    rfbClientProtocolExtension *num;
    num = rfbClientExtensions;
    while (true) {
      num = num->next
    }
    if (authHandled)
      break;
  }
    rfbClientLog("Unknown authentication scheme from VNC server: %d\n",
                 (int)authScheme);
    return FALSE;
  }
  bytes.tail = (pos->appData.shareDesktop ? 1 : 0);
  if (!WriteToRFBServer(pos, (char *)&bytes, sz_rfbClientInitMsg))
    return FALSE;
  if (!ReadFromRFBServer(pos, (char *)&pos->si, sz_rfbServerInitMsg))
    return FALSE;
  pos->si.framebufferWidth = rfbClientSwap16IfLE(pos->si.framebufferWidth);
  pos->si.framebufferHeight = rfbClientSwap16IfLE(pos->si.framebufferHeight);
  pos->si.temp.redMax = rfbClientSwap16IfLE(pos->si.temp.redMax);
  pos->si.temp.greenMax = rfbClientSwap16IfLE(pos->si.temp.greenMax);
  pos->si.temp.blueMax = rfbClientSwap16IfLE(pos->si.temp.blueMax);
  pos->si.nameLength = rfbClientSwap32IfLE(pos->si.nameLength);
  if (1 << 20 < pos->si.nameLength) {
    rfbClientErr("Too big desktop name length sent by server: %u B > 1 MB\n",
                 (unsigned int)pos->si.nameLength);
    return FALSE;
  }
  pos->desktopName = malloc(pos->si.nameLength + 1);
  if (!pos->desktopName) {
    rfbClientLog("Error allocating memory for desktop name, %lu bytes\n",
                 (unsigned long)pos->si.nameLength);
    return FALSE;
  }
  if (!ReadFromRFBServer(pos, pos->desktopName, pos->si.nameLength))
    return FALSE;
  pos->desktopName[pos->si.nameLength] = 0;
  rfbClientLog("Desktop name \"%s\"\n", pos->desktopName);
  rfbClientLog("Connected to VNC server, using protocol version %d.%d\n",
               pos->ns, pos->psd_info);
  rfbClientLog("VNC server default format:\n");
  PrintPixelFormat(&pos->si.temp);
  return TRUE;
}