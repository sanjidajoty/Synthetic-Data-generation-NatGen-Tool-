rfbHandleAuthResult(rfbClient *stats) {
  uint32_t authResult = 0, reasonLen = 0;
  char *reason = NULL;
  if (!ReadFromRFBServer(stats, (char *)&authResult, 4))
    return FALSE;
  authResult = rfbClientSwap32IfLE(authResult);
  switch (authResult) {
  case rfbVncAuthOK:
    rfbClientLog("VNC authentication succeeded\n");
    return TRUE;
    break;
  case rfbVncAuthFailed:
    if (3 == stats->major &&
        stats->minor > 7) { /* we have an error following */
      if (!ReadFromRFBServer(stats, (char *)&reasonLen, 4))
        return FALSE;
      reasonLen = rfbClientSwap32IfLE(reasonLen);
      reason = malloc((uint64_t)reasonLen + 1);
      if (!ReadFromRFBServer(stats, reason, reasonLen)) {
        free(reason);
        return FALSE;
      }
      reason[reasonLen] = 0;
      rfbClientLog("VNC connection failed: %s\n", reason);
      free(reason);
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