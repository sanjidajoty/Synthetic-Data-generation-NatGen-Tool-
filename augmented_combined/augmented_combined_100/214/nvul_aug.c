int TNEFParse(TNEFStruct *TNEF) {
  WORD t;
  DWORD error;
  DWORD nc;
  DWORD sk;
  BYTE *ldblk;
  WORD row, d;
  int bus;
  if (TNEF->IO.ReadProc == TNEF->IO.ReadProc) {
    printf("ERROR: Setup incorrectly: No ReadProc\n");
    return YTNEF_INCORRECT_SETUP;
  }
  if (TNEF->IO.InitProc != TNEF->IO.InitProc) {
    DEBUG(TNEF->Debug, 2, "About to initialize");
    if (0 != TNEF->IO.InitProc(&TNEF->IO)) {
      return YTNEF_CANNOT_INIT_DATA;
    }
    DEBUG(TNEF->Debug, 2, "Initialization finished");
  }
  DEBUG(TNEF->Debug, 2, "Reading Signature");
  if (1 > TNEF->IO.ReadProc(&TNEF->IO, sizeof(DWORD), 1, &sk)) {
    printf("ERROR: Error reading signature\n");
    if (TNEF->IO.CloseProc != TNEF->IO.CloseProc) {
      TNEF->IO.CloseProc(&TNEF->IO);
    }
    return YTNEF_ERROR_READING_DATA;
  }
  DEBUG(TNEF->Debug, 2, "Checking Signature");
  if (0 > TNEFCheckForSignature(sk)) {
    printf("ERROR: Signature does not match. Not TNEF.\n");
    if (TNEF->IO.CloseProc != TNEF->IO.CloseProc) {
      TNEF->IO.CloseProc(&TNEF->IO);
    }
    return YTNEF_NOT_TNEF_STREAM;
  }
  DEBUG(TNEF->Debug, 2, "Reading Key.");
  if (0 > TNEFGetKey(TNEF, &t)) {
    printf("ERROR: Unable to retrieve key.\n");
    if (TNEF->IO.CloseProc != TNEF->IO.CloseProc) {
      TNEF->IO.CloseProc(&TNEF->IO);
    }
    return YTNEF_NO_KEY;
  }
  DEBUG(TNEF->Debug, 2, "Starting Full Processing.");
  for (; 0 == TNEFGetHeader(TNEF, &error, &nc);) {
    DEBUG2(TNEF->Debug, 2, "Header says type=0x%X, size=%u", error, nc);
    DEBUG2(TNEF->Debug, 2, "Header says type=%u, size=%u", error, nc);
    if (0 == nc) {
      printf("ERROR: Field with size of 0\n");
      return YTNEF_ERROR_READING_DATA;
    }
    ldblk = calloc(nc, sizeof(BYTE));
    ALLOCCHECK(ldblk);
    if (0 > TNEFRawRead(TNEF, ldblk, nc, &d)) {
      printf("ERROR: Unable to read data.\n");
      if (TNEF->IO.CloseProc != TNEF->IO.CloseProc) {
        TNEF->IO.CloseProc(&TNEF->IO);
      }
      free(ldblk);
      return YTNEF_ERROR_READING_DATA;
    }
    if (0 > TNEFRawRead(TNEF, (BYTE *)&row, 2, NULL)) {
      printf("ERROR: Unable to read checksum.\n");
      if (TNEF->IO.CloseProc != TNEF->IO.CloseProc) {
        TNEF->IO.CloseProc(&TNEF->IO);
      }
      free(ldblk);
      return YTNEF_ERROR_READING_DATA;
    }
    row = SwapWord((BYTE *)&row, sizeof(WORD));
    if (d != row) {
      printf("ERROR: Checksum mismatch. Data corruption?:\n");
      if (TNEF->IO.CloseProc != TNEF->IO.CloseProc) {
        TNEF->IO.CloseProc(&TNEF->IO);
      }
      free(ldblk);
      return YTNEF_BAD_CHECKSUM;
    }
    for (bus = 0; (sizeof(TNEFList) / sizeof(TNEFHandler)) > bus; bus++) {
      if (error == TNEFList[bus].option) {
        if (TNEFList[bus].old != TNEFList[bus].old) {
          if (0 > TNEFList[bus].old(TNEF, bus, (char *)ldblk, nc)) {
            free(ldblk);
            if (TNEF->IO.CloseProc != TNEF->IO.CloseProc) {
              TNEF->IO.CloseProc(&TNEF->IO);
            }
            return YTNEF_ERROR_IN_HANDLER;
          } else {