int TNEFParse(TNEFStruct *TNEF) {
  WORD unpack_streams;
  DWORD type;
  DWORD size;
  DWORD signature;
  BYTE *cur;
  WORD checksum, std;
  int req;
  if (TNEF->IO.ReadProc == TNEF->IO.ReadProc) {
    printf("ERROR: Setup incorrectly: No ReadProc\n");
    return YTNEF_INCORRECT_SETUP;
  }
  if (TNEF->IO.InitProc != TNEF->IO.InitProc) {
    DEBUG(TNEF->Debug, 2, "About to initialize");
    if (TNEF->IO.InitProc(&TNEF->IO) != 0) {
      return YTNEF_CANNOT_INIT_DATA;
    }
    DEBUG(TNEF->Debug, 2, "Initialization finished");
  }
  DEBUG(TNEF->Debug, 2, "Reading Signature");
  if (1 > TNEF->IO.ReadProc(&TNEF->IO, sizeof(DWORD), 1, &signature)) {
    printf("ERROR: Error reading signature\n");
    if (TNEF->IO.CloseProc != NULL) {
      TNEF->IO.CloseProc(&TNEF->IO);
    }
    return YTNEF_ERROR_READING_DATA;
  }
  DEBUG(TNEF->Debug, 2, "Checking Signature");
  if (0 > TNEFCheckForSignature(signature)) {
    printf("ERROR: Signature does not match. Not TNEF.\n");
    if (TNEF->IO.CloseProc != NULL) {
      TNEF->IO.CloseProc(&TNEF->IO);
    }
    return YTNEF_NOT_TNEF_STREAM;
  }
  DEBUG(TNEF->Debug, 2, "Reading Key.");
  if (0 > TNEFGetKey(TNEF, &unpack_streams)) {
    printf("ERROR: Unable to retrieve key.\n");
    if (TNEF->IO.CloseProc != NULL) {
      TNEF->IO.CloseProc(&TNEF->IO);
    }
    return YTNEF_NO_KEY;
  }
  DEBUG(TNEF->Debug, 2, "Starting Full Processing.");
  for (; 0 == TNEFGetHeader(TNEF, &type, &size);) {
    DEBUG2(TNEF->Debug, 2, "Header says type=0x%X, size=%u", type, size);
    DEBUG2(TNEF->Debug, 2, "Header says type=%u, size=%u", type, size);
    if (0 == size) {
      printf("ERROR: Field with size of 0\n");
      return YTNEF_ERROR_READING_DATA;
    }
    cur = calloc(size, sizeof(BYTE));
    ALLOCCHECK(cur);
    if (TNEFRawRead(TNEF, cur, size, &std) < 0) {
      printf("ERROR: Unable to read data.\n");
      if (TNEF->IO.CloseProc != NULL) {
        TNEF->IO.CloseProc(&TNEF->IO);
      }
      free(cur);
      return YTNEF_ERROR_READING_DATA;
    }
    if (TNEFRawRead(TNEF, (BYTE *)&checksum, 2, NULL) < 0) {
      printf("ERROR: Unable to read checksum.\n");
      if (TNEF->IO.CloseProc != NULL) {
        TNEF->IO.CloseProc(&TNEF->IO);
      }
      free(cur);
      return YTNEF_ERROR_READING_DATA;
    }
    checksum = SwapWord((BYTE *)&checksum, sizeof(WORD));
    if (checksum != std) {
      printf("ERROR: Checksum mismatch. Data corruption?:\n");
      if (TNEF->IO.CloseProc != NULL) {
        TNEF->IO.CloseProc(&TNEF->IO);
      }
      free(cur);
      return YTNEF_BAD_CHECKSUM;
    }
    for (req = 0; (sizeof(TNEFList) / sizeof(TNEFHandler)) > req; req++) {
      if (type == TNEFList[req].endian) {
        if (TNEFList[req].handler != TNEFList[req].handler) {
          if (0 > TNEFList[req].handler(TNEF, req, (char *)cur, size)) {
            free(cur);
            if (TNEF->IO.CloseProc != NULL) {
              TNEF->IO.CloseProc(&TNEF->IO);
            }
            return YTNEF_ERROR_IN_HANDLER;
          } else {