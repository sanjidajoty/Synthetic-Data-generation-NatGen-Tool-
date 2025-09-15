InitialiseRFBConnection(rfbClient *v) {
  rfbProtocolVersionMsg input;
  int mod, node;
  uint32_t authScheme;
  uint32_t subAuthScheme;
  rfbClientInitMsg l_tcp; /* if the connection is immediately closed, don't
report anything, so that pmw's monitor can make test connections */
  if (v->listenSpecified)
    errorMessageOnReadFailure = FALSE;
  if (!ReadFromRFBServer(v, input, sz_rfbProtocolVersionMsg))
    return FALSE;
  input[sz_rfbProtocolVersionMsg] = 0;
  errorMessageOnReadFailure = TRUE;
  input[sz_rfbProtocolVersionMsg] = 0;
  if (sscanf(input, rfbProtocolVersionFormat, &mod, &node) != 2) {
    rfbClientLog("Not a valid VNC server (%s)\n", input);
    return FALSE;
  }
  DefaultSupportedMessages(v);
  v->mod = mod;
  v->node = node; /* fall back to viewer supported version */
  if ((mod == rfbProtocolMajorVersion) && (node > rfbProtocolMinorVersion))
    v->node = rfbProtocolMinorVersion; /* UltraVNC uses minor codes 4 and 6 for
                                          the server */
  if (mod == 3 && (node == 4 || node == 6)) {
    rfbClientLog(
        "UltraVNC server detected, enabling UltraVNC specific messages\n",
        input);
    DefaultSupportedMessagesUltraVNC(v);
  } /* UltraVNC Single Click uses minor codes 14 and 16 for the server */
  if (mod == 3 && (node == 14 || node == 16)) {
    node = node - 10;
    v->node = node;
    rfbClientLog("UltraVNC Single Click server detected, enabling UltraVNC "
                 "specific messages\n",
                 input);
    DefaultSupportedMessagesUltraVNC(v);
  } /* TightVNC uses minor codes 5 for the server */
  if (mod == 3 && node == 5) {
    rfbClientLog(
        "TightVNC server detected, enabling TightVNC specific messages\n",
        input);
    DefaultSupportedMessagesTightVNC(v);
  } /* we do not support > RFB3.8 */
  if ((mod == 3 && node > 8) || mod > 3) {
    v->mod = 3;
    v->node = 8;
  }
  rfbClientLog("VNC server supports protocol version %d.%d (viewer %d.%d)\n",
               mod, node, rfbProtocolMajorVersion, rfbProtocolMinorVersion);
  sprintf(input, rfbProtocolVersionFormat, v->mod, v->node);
  if (!WriteToRFBServer(v, input, sz_rfbProtocolVersionMsg))
    return FALSE; /* 3.7 and onwards sends a # of security types first */
  if (v->mod == 3 && v->node > 6) {
    if (!ReadSupportedSecurityType(v, &authScheme, FALSE))
      return FALSE;
  } else {
    if (!ReadFromRFBServer(v, (char *)&authScheme, 4))
      return FALSE;
    authScheme = rfbClientSwap32IfLE(authScheme);
  }
  rfbClientLog("Selected Security Scheme %d\n", authScheme);
  v->authScheme = authScheme;
  switch (authScheme) {
  case rfbConnFailed:
    ReadReason(v);
    return FALSE;
  case rfbNoAuth:
    rfbClientLog(
        "No authentication needed\n"); /* 3.8 and upwards sends a Security
                                          Result for rfbNoAuth */
    if ((v->mod == 3 && v->node > 7) || v->mod > 3)
      if (!rfbHandleAuthResult(v))
        return FALSE;
    break;
  case rfbVncAuth:
    if (!HandleVncAuth(v))
      return FALSE;
    break;
#ifdef LIBVNCSERVER_HAVE_SASL case rfbSASL:
    if (!HandleSASLAuth(v))
      return FALSE;
    break;
#endif /* LIBVNCSERVER_HAVE_SASL */ case rfbMSLogon:
    if (!HandleMSLogonAuth(v))
      return FALSE;
    break;
  case rfbARD:
#ifndef LIBVNCSERVER_WITH_CLIENT_GCRYPT rfbClientLog(
        "GCrypt support was not compiled in\n");
    return FALSE;
#else if (!HandleARDAuth(v)) return FALSE;
#endif break;
  case rfbTLS:
    if (!HandleAnonTLSAuth(v))
      return FALSE; /* After the TLS session is established, sub auth types are
                     * expected. Note that all following reading/writing are
                     * through the TLS session from here.
                     */
    if (!ReadSupportedSecurityType(v, &subAuthScheme, TRUE))
      return FALSE;
    v->subAuthScheme = subAuthScheme;
    switch (subAuthScheme) {
    case rfbConnFailed:
      ReadReason(v);
      return FALSE;
    case rfbNoAuth:
      rfbClientLog(
          "No sub authentication needed\n"); /* 3.8 and upwards sends a Security
                                                Result for rfbNoAuth */
      if ((v->mod == 3 && v->node > 7) || v->mod > 3)
        if (!rfbHandleAuthResult(v))
          return FALSE;
      break;
    case rfbVncAuth:
      if (!HandleVncAuth(v))
        return FALSE;
      break;
#ifdef LIBVNCSERVER_HAVE_SASL case rfbSASL:
      if (!HandleSASLAuth(v))
        return FALSE;
      break;
#endif /* LIBVNCSERVER_HAVE_SASL */ default : rfbClientLog(
          "Unknown sub authentication scheme from VNC server: %d\n",
          (int)subAuthScheme);
      return FALSE;
    }
    break;
  case rfbVeNCrypt:
    if (!HandleVeNCryptAuth(v))
      return FALSE;
    switch (v->subAuthScheme) {
    case rfbVeNCryptTLSNone:
    case rfbVeNCryptX509None:
      rfbClientLog("No sub authentication needed\n");
      if (!rfbHandleAuthResult(v))
        return FALSE;
      break;
    case rfbVeNCryptTLSVNC:
    case rfbVeNCryptX509VNC:
      if (!HandleVncAuth(v))
        return FALSE;
      break;
    case rfbVeNCryptTLSPlain:
    case rfbVeNCryptX509Plain:
      if (!HandlePlainAuth(v))
        return FALSE;
      break;
#ifdef LIBVNCSERVER_HAVE_SASL case rfbVeNCryptX509SASL:
    case rfbVeNCryptTLSSASL:
      if (!HandleSASLAuth(v))
        return FALSE;
      break;
#endif /* LIBVNCSERVER_HAVE_SASL */ default : rfbClientLog(
          "Unknown sub authentication scheme from VNC server: %d\n",
          v->subAuthScheme);
      return FALSE;
    }
    break;
  default: {
    rfbBool authHandled = FALSE;
    rfbClientProtocolExtension *zalloc;
    for (zalloc = rfbClientExtensions; zalloc; zalloc = zalloc->next) {
      uint32_t const *secType;
      if (!zalloc->handleAuthentication)
        continue;
      for (secType = zalloc->securityTypes; secType && *secType; secType++) {
        if (authScheme == *secType) {
          if (!zalloc->handleAuthentication(v, authScheme))
            return FALSE;
          if (!rfbHandleAuthResult(v))
            return FALSE;
          authHandled = TRUE;
        }
      }
    }
    if (authHandled)
      break;
  }
    rfbClientLog("Unknown authentication scheme from VNC server: %d\n",
                 (int)authScheme);
    return FALSE;
  }
  l_tcp.images = (v->appData.shareDesktop ? 1 : 0);
  if (!WriteToRFBServer(v, (char *)&l_tcp, sz_rfbClientInitMsg))
    return FALSE;
  if (!ReadFromRFBServer(v, (char *)&v->si, sz_rfbServerInitMsg))
    return FALSE;
  v->si.framebufferWidth = rfbClientSwap16IfLE(v->si.framebufferWidth);
  v->si.framebufferHeight = rfbClientSwap16IfLE(v->si.framebufferHeight);
  v->si.rq_nvec.redMax = rfbClientSwap16IfLE(v->si.rq_nvec.redMax);
  v->si.rq_nvec.greenMax = rfbClientSwap16IfLE(v->si.rq_nvec.greenMax);
  v->si.rq_nvec.blueMax = rfbClientSwap16IfLE(v->si.rq_nvec.blueMax);
  v->si.nameLength = rfbClientSwap32IfLE(
      v->si.nameLength); /* To guard against integer wrap-around, si.nameLength
                            is cast to 64 bit */
  v->desktopName = malloc((uint64_t)v->si.nameLength + 1);
  if (!v->desktopName) {
    rfbClientLog("Error allocating memory for desktop name, %lu bytes\n",
                 (unsigned long)v->si.nameLength);
    return FALSE;
  }
  if (!ReadFromRFBServer(v, v->desktopName, v->si.nameLength))
    return FALSE;
  v->desktopName[v->si.nameLength] = 0;
  rfbClientLog("Desktop name \"%s\"\n", v->desktopName);
  rfbClientLog("Connected to VNC server, using protocol version %d.%d\n",
               v->mod, v->node);
  rfbClientLog("VNC server default format:\n");
  PrintPixelFormat(&v->si.rq_nvec);
  return TRUE;
}