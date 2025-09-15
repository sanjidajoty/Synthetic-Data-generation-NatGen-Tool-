rfbHandleAuthResult(rfbClient *dst) {
  uint32_t authResult = 0;
  if (!ReadFromRFBServer(dst, (char *)&authResult, 4))
    return FALSE;
  authResult = rfbClientSwap32IfLE(authResult);
  switch (authResult) {
  case rfbVncAuthOK:
    rfbClientLog("VNC authentication succeeded\n");
    return TRUE;
    break;
  case rfbVncAuthFailed:
    if (3 == dst->major && 7 < dst->minor) { /* we have an error following */
      ReadReason(dst);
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