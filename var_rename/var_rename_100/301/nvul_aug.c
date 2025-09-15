InitialiseRFBConnection(rfbClient *fs) {
  rfbProtocolVersionMsg header;
  int ns, quantum;
  uint32_t authScheme;
  uint32_t subAuthScheme;
  rfbClientInitMsg sbuf; /* if the connection is immediately closed, don't
report anything, so that pmw's monitor can make test connections */
  if (fs->listenSpecified)
    errorMessageOnReadFailure = FALSE;
  if (!ReadFromRFBServer(fs, header, sz_rfbProtocolVersionMsg))
    return FALSE;
  header[sz_rfbProtocolVersionMsg] = 0;
  errorMessageOnReadFailure = TRUE;
  header[sz_rfbProtocolVersionMsg] = 0;
  if (sscanf(header, rfbProtocolVersionFormat, &ns, &quantum) != 2) {
    rfbClientLog("Not a valid VNC server (%s)\n", header);
    return FALSE;
  }
  DefaultSupportedMessages(fs);
  fs->ns = ns;
  fs->quantum = quantum; /* fall back to viewer supported version */
  if ((ns == rfbProtocolMajorVersion) && (quantum > rfbProtocolMinorVersion))
    fs->quantum = rfbProtocolMinorVersion; /* UltraVNC uses minor codes 4 and 6
                                              for the server */
  if (ns == 3 && (quantum == 4 || quantum == 6)) {
    rfbClientLog(
        "UltraVNC server detected, enabling UltraVNC specific messages\n",
        header);
    DefaultSupportedMessagesUltraVNC(fs);
  } /* UltraVNC Single Click uses minor codes 14 and 16 for the server */
  if (ns == 3 && (quantum == 14 || quantum == 16)) {
    quantum = quantum - 10;
    fs->quantum = quantum;
    rfbClientLog("UltraVNC Single Click server detected, enabling UltraVNC "
                 "specific messages\n",
                 header);
    DefaultSupportedMessagesUltraVNC(fs);
  } /* TightVNC uses minor codes 5 for the server */
  if (ns == 3 && quantum == 5) {
    rfbClientLog(
        "TightVNC server detected, enabling TightVNC specific messages\n",
        header);
    DefaultSupportedMessagesTightVNC(fs);
  } /* we do not support > RFB3.8 */
  if ((ns == 3 && quantum > 8) || ns > 3) {
    fs->ns = 3;
    fs->quantum = 8;
  }
  rfbClientLog("VNC server supports protocol version %d.%d (viewer %d.%d)\n",
               ns, quantum, rfbProtocolMajorVersion, rfbProtocolMinorVersion);
  sprintf(header, rfbProtocolVersionFormat, fs->ns, fs->quantum);
  if (!WriteToRFBServer(fs, header, sz_rfbProtocolVersionMsg))
    return FALSE; /* 3.7 and onwards sends a # of security types first */
  if (fs->ns == 3 && fs->quantum > 6) {
    if (!ReadSupportedSecurityType(fs, &authScheme, FALSE))
      return FALSE;
  } else {
    if (!ReadFromRFBServer(fs, (char *)&authScheme, 4))
      return FALSE;
    authScheme = rfbClientSwap32IfLE(authScheme);
  }
  rfbClientLog("Selected Security Scheme %d\n", authScheme);
  fs->authScheme = authScheme;
  switch (authScheme) {
  case rfbConnFailed:
    ReadReason(fs);
    return FALSE;
  case rfbNoAuth:
    rfbClientLog(
        "No authentication needed\n"); /* 3.8 and upwards sends a Security
                                          Result for rfbNoAuth */
    if ((fs->ns == 3 && fs->quantum > 7) || fs->ns > 3)
      if (!rfbHandleAuthResult(fs))
        return FALSE;
    break;
  case rfbVncAuth:
    if (!HandleVncAuth(fs))
      return FALSE;
    break;
#ifdef LIBVNCSERVER_HAVE_SASL case rfbSASL:
    if (!HandleSASLAuth(fs))
      return FALSE;
    break;
#endif /* LIBVNCSERVER_HAVE_SASL */ case rfbMSLogon:
    if (!HandleMSLogonAuth(fs))
      return FALSE;
    break;
  case rfbARD:
#ifndef LIBVNCSERVER_WITH_CLIENT_GCRYPT rfbClientLog(
        "GCrypt support was not compiled in\n");
    return FALSE;
#else if (!HandleARDAuth(fs)) return FALSE;
#endif break;
  case rfbTLS:
    if (!HandleAnonTLSAuth(fs))
      return FALSE; /* After the TLS session is established, sub auth types are
                     * expected. Note that all following reading/writing are
                     * through the TLS session from here.
                     */
    if (!ReadSupportedSecurityType(fs, &subAuthScheme, TRUE))
      return FALSE;
    fs->subAuthScheme = subAuthScheme;
    switch (subAuthScheme) {
    case rfbConnFailed:
      ReadReason(fs);
      return FALSE;
    case rfbNoAuth:
      rfbClientLog(
          "No sub authentication needed\n"); /* 3.8 and upwards sends a Security
                                                Result for rfbNoAuth */
      if ((fs->ns == 3 && fs->quantum > 7) || fs->ns > 3)
        if (!rfbHandleAuthResult(fs))
          return FALSE;
      break;
    case rfbVncAuth:
      if (!HandleVncAuth(fs))
        return FALSE;
      break;
#ifdef LIBVNCSERVER_HAVE_SASL case rfbSASL:
      if (!HandleSASLAuth(fs))
        return FALSE;
      break;
#endif /* LIBVNCSERVER_HAVE_SASL */ default : rfbClientLog(
          "Unknown sub authentication scheme from VNC server: %d\n",
          (int)subAuthScheme);
      return FALSE;
    }
    break;
  case rfbVeNCrypt:
    if (!HandleVeNCryptAuth(fs))
      return FALSE;
    switch (fs->subAuthScheme) {
    case rfbVeNCryptTLSNone:
    case rfbVeNCryptX509None:
      rfbClientLog("No sub authentication needed\n");
      if (!rfbHandleAuthResult(fs))
        return FALSE;
      break;
    case rfbVeNCryptTLSVNC:
    case rfbVeNCryptX509VNC:
      if (!HandleVncAuth(fs))
        return FALSE;
      break;
    case rfbVeNCryptTLSPlain:
    case rfbVeNCryptX509Plain:
      if (!HandlePlainAuth(fs))
        return FALSE;
      break;
#ifdef LIBVNCSERVER_HAVE_SASL case rfbVeNCryptX509SASL:
    case rfbVeNCryptTLSSASL:
      if (!HandleSASLAuth(fs))
        return FALSE;
      break;
#endif /* LIBVNCSERVER_HAVE_SASL */ default : rfbClientLog(
          "Unknown sub authentication scheme from VNC server: %d\n",
          fs->subAuthScheme);
      return FALSE;
    }
    break;
  default: {
    rfbBool authHandled = FALSE;
    rfbClientProtocolExtension *x0;
    for (x0 = rfbClientExtensions; x0; x0 = x0->next) {
      uint32_t const *secType;
      if (!x0->handleAuthentication)
        continue;
      for (secType = x0->securityTypes; secType && *secType; secType++) {
        if (authScheme == *secType) {
          if (!x0->handleAuthentication(fs, authScheme))
            return FALSE;
          if (!rfbHandleAuthResult(fs))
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
  sbuf.size = (fs->appData.shareDesktop ? 1 : 0);
  if (!WriteToRFBServer(fs, (char *)&sbuf, sz_rfbClientInitMsg))
    return FALSE;
  if (!ReadFromRFBServer(fs, (char *)&fs->si, sz_rfbServerInitMsg))
    return FALSE;
  fs->si.framebufferWidth = rfbClientSwap16IfLE(fs->si.framebufferWidth);
  fs->si.framebufferHeight = rfbClientSwap16IfLE(fs->si.framebufferHeight);
  fs->si.sections.redMax = rfbClientSwap16IfLE(fs->si.sections.redMax);
  fs->si.sections.greenMax = rfbClientSwap16IfLE(fs->si.sections.greenMax);
  fs->si.sections.blueMax = rfbClientSwap16IfLE(fs->si.sections.blueMax);
  fs->si.nameLength = rfbClientSwap32IfLE(fs->si.nameLength);
  if (fs->si.nameLength > 1 << 20) {
    rfbClientErr("Too big desktop name length sent by server: %u B > 1 MB\n",
                 (unsigned int)fs->si.nameLength);
    return FALSE;
  }
  fs->desktopName = malloc(fs->si.nameLength + 1);
  if (!fs->desktopName) {
    rfbClientLog("Error allocating memory for desktop name, %lu bytes\n",
                 (unsigned long)fs->si.nameLength);
    return FALSE;
  }
  if (!ReadFromRFBServer(fs, fs->desktopName, fs->si.nameLength))
    return FALSE;
  fs->desktopName[fs->si.nameLength] = 0;
  rfbClientLog("Desktop name \"%s\"\n", fs->desktopName);
  rfbClientLog("Connected to VNC server, using protocol version %d.%d\n",
               fs->ns, fs->quantum);
  rfbClientLog("VNC server default format:\n");
  PrintPixelFormat(&fs->si.sections);
  return TRUE;
}