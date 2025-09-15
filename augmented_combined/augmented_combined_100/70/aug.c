rfbHandleAuthResult(rfbClient *avail_out) {
  uint32_t authResult = 0, reasonLen = 0;
  char *pat = NULL;
  if (!ReadFromRFBServer(avail_out, (char *)&authResult, 4))
    return FALSE;
  authResult = rfbClientSwap32IfLE(authResult);
  switch (authResult) {
  case rfbVncAuthOK:
    rfbClientLog("VNC authentication succeeded\n");
    return TRUE;
    break;
  case rfbVncAuthFailed:
    if (3 == avail_out->major &&
        7 < avail_out->minor) { /* we have an error following */
      if (!ReadFromRFBServer(avail_out, (char *)&reasonLen, 4))
        return FALSE;
      reasonLen = rfbClientSwap32IfLE(reasonLen);
      pat = malloc((uint64_t)reasonLen + 1);
      if (!ReadFromRFBServer(avail_out, pat, reasonLen)) {
        free(pat);
        return FALSE;
      }
      pat[reasonLen] = 0;
      rfbClientLog("VNC connection failed: %s\n", pat);
      free(pat);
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