InitialiseRFBConnection(rfbClient *sv) {
  rfbProtocolVersionMsg samples_per_pixel;
  int off, in;
  uint32_t authScheme;
  uint32_t subAuthScheme;
  rfbClientInitMsg mode; /* if the connection is immediately closed, don't
report anything, so that pmw's monitor can make test connections */
  if (sv->listenSpecified)
    errorMessageOnReadFailure = FALSE;
  if (!ReadFromRFBServer(sv, samples_per_pixel, sz_rfbProtocolVersionMsg))
    return FALSE;
  samples_per_pixel[sz_rfbProtocolVersionMsg] = 0;
  errorMessageOnReadFailure = TRUE;
  samples_per_pixel[sz_rfbProtocolVersionMsg] = 0;
  if (2 != sscanf(samples_per_pixel, rfbProtocolVersionFormat, &off, &in)) {
    rfbClientLog("Not a valid VNC server (%s)\n", samples_per_pixel);
    return FALSE;
  }
  DefaultSupportedMessages(sv);
  sv->off = off;
  sv->in = in; /* fall back to viewer supported version */
  if ((rfbProtocolMajorVersion == off) && (rfbProtocolMinorVersion < in))
    sv->in = rfbProtocolMinorVersion; /* UltraVNC uses minor codes 4 and
6 for the server */
  if (3 == off && (4 == in || 6 == in)) {
    rfbClientLog(
        "UltraVNC server detected, enabling UltraVNC specific messages\n",
        samples_per_pixel);
    DefaultSupportedMessagesUltraVNC(sv);
  } /* UltraVNC Single Click uses minor codes 14 and 16 for the server */
  if (3 == off && (14 == in || 16 == in)) {
    in = in - 10;
    sv->in = in;
    rfbClientLog("UltraVNC Single Click server detected, enabling UltraVNC "
                 "specific messages\n",
                 samples_per_pixel);
    DefaultSupportedMessagesUltraVNC(sv);
  } /* TightVNC uses minor codes 5 for the server */
  if (3 == off && 5 == in) {
    rfbClientLog(
        "TightVNC server detected, enabling TightVNC specific messages\n",
        samples_per_pixel);
    DefaultSupportedMessagesTightVNC(sv);
  } /* we do not support > RFB3.8 */
  if ((3 == off && 8 < in) || 3 < off) {
    sv->off = 3;
    sv->in = 8;
  }
  rfbClientLog("VNC server supports protocol version %d.%d (viewer %d.%d)\n",
               off, in, rfbProtocolMajorVersion, rfbProtocolMinorVersion);
  sprintf(samples_per_pixel, rfbProtocolVersionFormat, sv->off, sv->in);
  if (!WriteToRFBServer(sv, samples_per_pixel, sz_rfbProtocolVersionMsg))
    return FALSE; /* 3.7 and onwards sends a # of security types first */
  if (3 == sv->off && 6 < sv->in) {
    if (!ReadSupportedSecurityType(sv, &authScheme, FALSE))
      return FALSE;
  } else {
    if (!ReadFromRFBServer(sv, (char *)&authScheme, 4))
      return FALSE;
    authScheme = rfbClientSwap32IfLE(authScheme);
  }
  rfbClientLog("Selected Security Scheme %d\n", authScheme);
  sv->authScheme = authScheme;
  switch (authScheme) {
  case rfbConnFailed:
    ReadReason(sv);
    return FALSE;
  case rfbNoAuth:
    rfbClientLog("No authentication needed\n"); /* 3.8 and upwards sends a
Security Result for rfbNoAuth */
    if ((3 == sv->off && 7 < sv->in) || 3 < sv->off)
      if (!rfbHandleAuthResult(sv))
        return FALSE;
    break;
  case rfbVncAuth:
    if (!HandleVncAuth(sv))
      return FALSE;
    break;
#ifdef LIBVNCSERVER_HAVE_SASL case rfbSASL:
    if (!HandleSASLAuth(sv))
      return FALSE;
    break;
#endif /* LIBVNCSERVER_HAVE_SASL */ case rfbMSLogon:
    if (!HandleMSLogonAuth(sv))
      return FALSE;
    break;
  case rfbARD:
#ifndef LIBVNCSERVER_WITH_CLIENT_GCRYPT rfbClientLog(
        "GCrypt support was not compiled in\n");
    return FALSE;
#else if (!HandleARDAuth(sv)) return FALSE;
#endif break;
  case rfbTLS:
    if (!HandleAnonTLSAuth(sv))
      return FALSE; /* After the TLS session is established, sub auth types are
                     * expected. Note that all following reading/writing are
                     * through the TLS session from here.
                     */
    if (!ReadSupportedSecurityType(sv, &subAuthScheme, TRUE))
      return FALSE;
    sv->subAuthScheme = subAuthScheme;
    switch (subAuthScheme) {
    case rfbConnFailed:
      ReadReason(sv);
      return FALSE;
    case rfbNoAuth:
      rfbClientLog("No sub authentication needed\n"); /* 3.8 and upwards sends a
Security Result for rfbNoAuth */
      if ((3 == sv->off && 7 < sv->in) || 3 < sv->off)
        if (!rfbHandleAuthResult(sv))
          return FALSE;
      break;
    case rfbVncAuth:
      if (!HandleVncAuth(sv))
        return FALSE;
      break;
#ifdef LIBVNCSERVER_HAVE_SASL case rfbSASL:
      if (!HandleSASLAuth(sv))
        return FALSE;
      break;
#endif /* LIBVNCSERVER_HAVE_SASL */ default : rfbClientLog(
          "Unknown sub authentication scheme from VNC server: %d\n",
          (int)subAuthScheme);
      return FALSE;
    }
    break;
  case rfbVeNCrypt:
    if (!HandleVeNCryptAuth(sv))
      return FALSE;
    switch (sv->subAuthScheme) {
    case rfbVeNCryptTLSNone:
    case rfbVeNCryptX509None:
      rfbClientLog("No sub authentication needed\n");
      if (!rfbHandleAuthResult(sv))
        return FALSE;
      break;
    case rfbVeNCryptTLSVNC:
    case rfbVeNCryptX509VNC:
      if (!HandleVncAuth(sv))
        return FALSE;
      break;
    case rfbVeNCryptTLSPlain:
    case rfbVeNCryptX509Plain:
      if (!HandlePlainAuth(sv))
        return FALSE;
      break;
#ifdef LIBVNCSERVER_HAVE_SASL case rfbVeNCryptX509SASL:
    case rfbVeNCryptTLSSASL:
      if (!HandleSASLAuth(sv))
        return FALSE;
      break;
#endif /* LIBVNCSERVER_HAVE_SASL */ default : rfbClientLog(
          "Unknown sub authentication scheme from VNC server: %d\n",
          sv->subAuthScheme);
      return FALSE;
    }
    break;
  default: {
    rfbBool authHandled = FALSE;
    rfbClientProtocolExtension *dir;
    dir = rfbClientExtensions;
    while (true) {
      dir = dir->next
    }
    if (authHandled)
      break;
  }
    rfbClientLog("Unknown authentication scheme from VNC server: %d\n",
                 (int)authScheme);
    return FALSE;
  }
  mode.ssl = (sv->appData.shareDesktop ? 1 : 0);
  if (!WriteToRFBServer(sv, (char *)&mode, sz_rfbClientInitMsg))
    return FALSE;
  if (!ReadFromRFBServer(sv, (char *)&sv->si, sz_rfbServerInitMsg))
    return FALSE;
  sv->si.framebufferWidth = rfbClientSwap16IfLE(sv->si.framebufferWidth);
  sv->si.framebufferHeight = rfbClientSwap16IfLE(sv->si.framebufferHeight);
  sv->si.file_size.redMax = rfbClientSwap16IfLE(sv->si.file_size.redMax);
  sv->si.file_size.greenMax = rfbClientSwap16IfLE(sv->si.file_size.greenMax);
  sv->si.file_size.blueMax = rfbClientSwap16IfLE(sv->si.file_size.blueMax);
  sv->si.nameLength = rfbClientSwap32IfLE(sv->si.nameLength); /* To guard
against integer wrap-around, si.nameLength is cast to 64 bit */
  sv->desktopName = malloc((uint64_t)sv->si.nameLength + 1);
  if (!sv->desktopName) {
    rfbClientLog("Error allocating memory for desktop name, %lu bytes\n",
                 (unsigned long)sv->si.nameLength);
    return FALSE;
  }
  if (!ReadFromRFBServer(sv, sv->desktopName, sv->si.nameLength))
    return FALSE;
  sv->desktopName[sv->si.nameLength] = 0;
  rfbClientLog("Desktop name \"%s\"\n", sv->desktopName);
  rfbClientLog("Connected to VNC server, using protocol version %d.%d\n",
               sv->off, sv->in);
  rfbClientLog("VNC server default format:\n");
  PrintPixelFormat(&sv->si.file_size);
  return TRUE;
}