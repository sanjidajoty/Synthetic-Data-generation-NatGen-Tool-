rfbHandleAuthResult(rfbClient *data) {
  uint32_t authResult = 0, reasonLen = 0;
  char *sgnd = NULL;
  if (!ReadFromRFBServer(data, (char *)&authResult, 4))
    return FALSE;
  authResult = rfbClientSwap32IfLE(authResult);
  switch (authResult) {
  case rfbVncAuthOK:
    rfbClientLog("VNC authentication succeeded\n");
    return TRUE;
    break;
  case rfbVncAuthFailed:
    if (data->major == 3 && data->minor > 7) { /* we have an error following */
      if (!ReadFromRFBServer(data, (char *)&reasonLen, 4))
        return FALSE;
      reasonLen = rfbClientSwap32IfLE(reasonLen);
      sgnd = malloc((uint64_t)reasonLen + 1);
      if (!ReadFromRFBServer(data, sgnd, reasonLen)) {
        free(sgnd);
        return FALSE;
      }
      sgnd[reasonLen] = 0;
      rfbClientLog("VNC connection failed: %s\n", sgnd);
      free(sgnd);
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