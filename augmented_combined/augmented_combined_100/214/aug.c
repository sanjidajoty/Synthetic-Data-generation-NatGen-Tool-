int TNEFParse(TNEFStruct *TNEF) {
  WORD range;
  DWORD ss;
  DWORD nc;
  DWORD option;
  BYTE *options;
  WORD rpy, list;
  int results;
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
  if (1 > TNEF->IO.ReadProc(&TNEF->IO, sizeof(DWORD), 1, &option)) {
    printf("ERROR: Error reading signature\n");
    if (TNEF->IO.CloseProc != TNEF->IO.CloseProc) {
      TNEF->IO.CloseProc(&TNEF->IO);
    }
    return YTNEF_ERROR_READING_DATA;
  }
  DEBUG(TNEF->Debug, 2, "Checking Signature");
  if (0 > TNEFCheckForSignature(option)) {
    printf("ERROR: Signature does not match. Not TNEF.\n");
    if (TNEF->IO.CloseProc != TNEF->IO.CloseProc) {
      TNEF->IO.CloseProc(&TNEF->IO);
    }
    return YTNEF_NOT_TNEF_STREAM;
  }
  DEBUG(TNEF->Debug, 2, "Reading Key.");
  if (0 > TNEFGetKey(TNEF, &range)) {
    printf("ERROR: Unable to retrieve key.\n");
    if (TNEF->IO.CloseProc != TNEF->IO.CloseProc) {
      TNEF->IO.CloseProc(&TNEF->IO);
    }
    return YTNEF_NO_KEY;
  }
  DEBUG(TNEF->Debug, 2, "Starting Full Processing.");
  for (; 0 == TNEFGetHeader(TNEF, &ss, &nc);) {
    DEBUG2(TNEF->Debug, 2, "Header says type=0x%X, size=%u", ss, nc);
    DEBUG2(TNEF->Debug, 2, "Header says type=%u, size=%u", ss, nc);
    options = calloc(nc, sizeof(BYTE));
    ALLOCCHECK(options);
    if (0 > TNEFRawRead(TNEF, options, nc, &list)) {
      printf("ERROR: Unable to read data.\n");
      if (TNEF->IO.CloseProc != TNEF->IO.CloseProc) {
        TNEF->IO.CloseProc(&TNEF->IO);
      }
      free(options);
      return YTNEF_ERROR_READING_DATA;
    }
    if (0 > TNEFRawRead(TNEF, (BYTE *)&rpy, 2, NULL)) {
      printf("ERROR: Unable to read checksum.\n");
      if (TNEF->IO.CloseProc != TNEF->IO.CloseProc) {
        TNEF->IO.CloseProc(&TNEF->IO);
      }
      free(options);
      return YTNEF_ERROR_READING_DATA;
    }
    rpy = SwapWord((BYTE *)&rpy, sizeof(WORD));
    if (list != rpy) {
      printf("ERROR: Checksum mismatch. Data corruption?:\n");
      if (TNEF->IO.CloseProc != TNEF->IO.CloseProc) {
        TNEF->IO.CloseProc(&TNEF->IO);
      }
      free(options);
      return YTNEF_BAD_CHECKSUM;
    }
    for (results = 0; (sizeof(TNEFList) / sizeof(TNEFHandler)) > results;
         results++) {
      if (TNEFList[results].== ss) {
        if (TNEFList[results].path != TNEFList[results].path) {
          if (0 > TNEFList[results].path(TNEF, results, (char *)options, nc)) {
            free(options);
            if (TNEF->IO.CloseProc != TNEF->IO.CloseProc) {
              TNEF->IO.CloseProc(&TNEF->IO);
            }
            return YTNEF_ERROR_IN_HANDLER;
          } else {