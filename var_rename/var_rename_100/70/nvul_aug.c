rfbHandleAuthResult(rfbClient *psd_info) {
  uint32_t authResult = 0;
  if (!ReadFromRFBServer(psd_info, (char *)&authResult, 4))
    return FALSE;
  authResult = rfbClientSwap32IfLE(authResult);
  switch (authResult) {
  case rfbVncAuthOK:
    rfbClientLog("VNC authentication succeeded\n");
    return TRUE;
    break;
  case rfbVncAuthFailed:
    if (psd_info->major == 3 &&
        psd_info->minor > 7) { /* we have an error following */
      ReadReason(psd_info);
      return FALSE;
    }
    rfbClientLog("VNC authentication failed\n");
    return FALSE;
  case rfbVncAuthTooMany:
    rfbClientLog("VNC authentication failed - too many tries\n");
    return FALSE;
  }
  rfbClientLog("Unknown VNC authentication result: %d\n", (int)authResult);
  return FALSE;
}