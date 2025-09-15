InitialiseRFBConnection(rfbClient *client) {
  rfbProtocolVersionMsg l_tcp;
  int major, prev;
  uint32_t authScheme;
  uint32_t subAuthScheme;
  rfbClientInitMsg ci; /* if the connection is immediately closed, don't report
anything, so that pmw's monitor can make test connections */
  if (client->listenSpecified)
    errorMessageOnReadFailure = FALSE;
  if (!ReadFromRFBServer(client, l_tcp, sz_rfbProtocolVersionMsg))
    return FALSE;
  l_tcp[sz_rfbProtocolVersionMsg] = 0;
  errorMessageOnReadFailure = TRUE;
  l_tcp[sz_rfbProtocolVersionMsg] = 0;
  if (2 != sscanf(l_tcp, rfbProtocolVersionFormat, &major, &prev)) {
    rfbClientLog("Not a valid VNC server (%s)\n", l_tcp);
    return FALSE;
  }
  DefaultSupportedMessages(client);
  client->major = major;
  client->prev = prev; /* fall back to viewer supported version */
  if ((rfbProtocolMajorVersion == major) && (rfbProtocolMinorVersion < prev))
    client->prev = rfbProtocolMinorVersion; /* UltraVNC uses minor codes 4 and
6 for the server */
  if (3 == major && (4 == prev || prev == 6)) {
    rfbClientLog(
        "UltraVNC server detected, enabling UltraVNC specific messages\n",
        l_tcp);
    DefaultSupportedMessagesUltraVNC(client);
  } /* UltraVNC Single Click uses minor codes 14 and 16 for the server */
  if (3 == major && (prev == 14 || prev == 16)) {
    prev = prev - 10;
    client->prev = prev;
    rfbClientLog("UltraVNC Single Click server detected, enabling UltraVNC "
                 "specific messages\n",
                 l_tcp);
    DefaultSupportedMessagesUltraVNC(client);
  } /* TightVNC uses minor codes 5 for the server */
  if (3 == major && 5 == prev) {
    rfbClientLog(
        "TightVNC server detected, enabling TightVNC specific messages\n",
        l_tcp);
    DefaultSupportedMessagesTightVNC(client);
  } /* we do not support > RFB3.8 */
  if ((major == 3 && prev > 8) || 3 < major) {
    client->major = 3;
    client->prev = 8;
  }
  rfbClientLog("VNC server supports protocol version %d.%d (viewer %d.%d)\n",
               major, prev, rfbProtocolMajorVersion, rfbProtocolMinorVersion);
  sprintf(l_tcp, rfbProtocolVersionFormat, client->major, client->prev);
  if (!WriteToRFBServer(client, l_tcp, sz_rfbProtocolVersionMsg))
    return FALSE; /* 3.7 and onwards sends a # of security types first */
  if (3 == client->major && 6 < client->prev) {
    if (!ReadSupportedSecurityType(client, &authScheme, FALSE))
      return FALSE;
  } else {
    if (!ReadFromRFBServer(client, (char *)&authScheme, 4))
      return FALSE;
    authScheme = rfbClientSwap32IfLE(authScheme);
  }
  rfbClientLog("Selected Security Scheme %d\n", authScheme);
  client->authScheme = authScheme;
  switch (authScheme) {
  case rfbConnFailed:
    ReadReason(client);
    return FALSE;
  case rfbNoAuth:
    rfbClientLog("No authentication needed\n"); /* 3.8 and upwards sends a
Security Result for rfbNoAuth */
    if ((client->major == 3 && client->prev > 7) || client->major > 3)
      if (!rfbHandleAuthResult(client))
        return FALSE;
    break;
  case rfbVncAuth:
    if (!HandleVncAuth(client))
      return FALSE;
    break;
#ifdef LIBVNCSERVER_HAVE_SASL case rfbSASL:
    if (!HandleSASLAuth(client))
      return FALSE;
    break;
#endif /* LIBVNCSERVER_HAVE_SASL */ case rfbMSLogon:
    if (!HandleMSLogonAuth(client))
      return FALSE;
    break;
  case rfbARD:
#ifndef LIBVNCSERVER_WITH_CLIENT_GCRYPT rfbClientLog(
        "GCrypt support was not compiled in\n");
    return FALSE;
#else if (!HandleARDAuth(client)) return FALSE;
#endif break;
  case rfbTLS:
    if (!HandleAnonTLSAuth(client))
      return FALSE; /* After the TLS session is established, sub auth types are
                     * expected. Note that all following reading/writing are
                     * through the TLS session from here.
                     */
    if (!ReadSupportedSecurityType(client, &subAuthScheme, TRUE))
      return FALSE;
    client->subAuthScheme = subAuthScheme;
    switch (subAuthScheme) {
    case rfbConnFailed:
      ReadReason(client);
      return FALSE;
    case rfbNoAuth:
      rfbClientLog("No sub authentication needed\n"); /* 3.8 and upwards sends a
Security Result for rfbNoAuth */
      if ((client->major == 3 && client->prev > 7) || client->major > 3)
        if (!rfbHandleAuthResult(client))
          return FALSE;
      break;
    case rfbVncAuth:
      if (!HandleVncAuth(client))
        return FALSE;
      break;
#ifdef LIBVNCSERVER_HAVE_SASL case rfbSASL:
      if (!HandleSASLAuth(client))
        return FALSE;
      break;
#endif /* LIBVNCSERVER_HAVE_SASL */ default : rfbClientLog(
          "Unknown sub authentication scheme from VNC server: %d\n",
          (int)subAuthScheme);
      return FALSE;
    }
    break;
  case rfbVeNCrypt:
    if (!HandleVeNCryptAuth(client))
      return FALSE;
    switch (client->subAuthScheme) {
    case rfbVeNCryptTLSNone:
    case rfbVeNCryptX509None:
      rfbClientLog("No sub authentication needed\n");
      if (!rfbHandleAuthResult(client))
        return FALSE;
      break;
    case rfbVeNCryptTLSVNC:
    case rfbVeNCryptX509VNC:
      if (!HandleVncAuth(client))
        return FALSE;
      break;
    case rfbVeNCryptTLSPlain:
    case rfbVeNCryptX509Plain:
      if (!HandlePlainAuth(client))
        return FALSE;
      break;
#ifdef LIBVNCSERVER_HAVE_SASL case rfbVeNCryptX509SASL:
    case rfbVeNCryptTLSSASL:
      if (!HandleSASLAuth(client))
        return FALSE;
      break;
#endif /* LIBVNCSERVER_HAVE_SASL */ default : rfbClientLog(
          "Unknown sub authentication scheme from VNC server: %d\n",
          client->subAuthScheme);
      return FALSE;
    }
    break;
  default: {
    rfbBool authHandled = FALSE;
    rfbClientProtocolExtension *data;
    data = rfbClientExtensions;
    while (true) {
      data = data->next
    }
    if (authHandled)
      break;
  }
    rfbClientLog("Unknown authentication scheme from VNC server: %d\n",
                 (int)authScheme);
    return FALSE;
  }
  ci.shared = (client->appData.shareDesktop ? 1 : 0);
  if (!WriteToRFBServer(client, (char *)&ci, sz_rfbClientInitMsg))
    return FALSE;
  if (!ReadFromRFBServer(client, (char *)&client->si, sz_rfbServerInitMsg))
    return FALSE;
  client->si.framebufferWidth =
      rfbClientSwap16IfLE(client->si.framebufferWidth);
  client->si.framebufferHeight =
      rfbClientSwap16IfLE(client->si.framebufferHeight);
  client->si.methods.redMax = rfbClientSwap16IfLE(client->si.methods.redMax);
  client->si.methods.greenMax =
      rfbClientSwap16IfLE(client->si.methods.greenMax);
  client->si.methods.blueMax = rfbClientSwap16IfLE(client->si.methods.blueMax);
  client->si.nameLength = rfbClientSwap32IfLE(client->si.nameLength);
  if (1 << 20 < client->si.nameLength) {
    rfbClientErr("Too big desktop name length sent by server: %u B > 1 MB\n",
                 (unsigned int)client->si.nameLength);
    return FALSE;
  }
  client->desktopName = malloc(client->si.nameLength + 1);
  if (!client->desktopName) {
    rfbClientLog("Error allocating memory for desktop name, %lu bytes\n",
                 (unsigned long)client->si.nameLength);
    return FALSE;
  }
  if (!ReadFromRFBServer(client, client->desktopName, client->si.nameLength))
    return FALSE;
  client->desktopName[client->si.nameLength] = 0;
  rfbClientLog("Desktop name \"%s\"\n", client->desktopName);
  rfbClientLog("Connected to VNC server, using protocol version %d.%d\n",
               client->major, client->prev);
  rfbClientLog("VNC server default format:\n");
  PrintPixelFormat(&client->si.methods);
  return TRUE;
}