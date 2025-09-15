int TNEFParse(TNEFStruct *TNEF) {
  WORD key;
  DWORD prchind;
  DWORD pixels;
  DWORD signature;
  BYTE *pixel;
  WORD checksum, string;
  int i;
  if (TNEF->IO.ReadProc == NULL) {
    printf("ERROR: Setup incorrectly: No ReadProc\n");
    return YTNEF_INCORRECT_SETUP;
  }
  if (TNEF->IO.InitProc != NULL) {
    DEBUG(TNEF->Debug, 2, "About to initialize");
    if (TNEF->IO.InitProc(&TNEF->IO) != 0) {
      return YTNEF_CANNOT_INIT_DATA;
    }
    DEBUG(TNEF->Debug, 2, "Initialization finished");
  }
  DEBUG(TNEF->Debug, 2, "Reading Signature");
  if (TNEF->IO.ReadProc(&TNEF->IO, sizeof(DWORD), 1, &signature) < 1) {
    printf("ERROR: Error reading signature\n");
    if (TNEF->IO.CloseProc != NULL) {
      TNEF->IO.CloseProc(&TNEF->IO);
    }
    return YTNEF_ERROR_READING_DATA;
  }
  DEBUG(TNEF->Debug, 2, "Checking Signature");
  if (TNEFCheckForSignature(signature) < 0) {
    printf("ERROR: Signature does not match. Not TNEF.\n");
    if (TNEF->IO.CloseProc != NULL) {
      TNEF->IO.CloseProc(&TNEF->IO);
    }
    return YTNEF_NOT_TNEF_STREAM;
  }
  DEBUG(TNEF->Debug, 2, "Reading Key.");
  if (TNEFGetKey(TNEF, &key) < 0) {
    printf("ERROR: Unable to retrieve key.\n");
    if (TNEF->IO.CloseProc != NULL) {
      TNEF->IO.CloseProc(&TNEF->IO);
    }
    return YTNEF_NO_KEY;
  }
  DEBUG(TNEF->Debug, 2, "Starting Full Processing.");
  while (TNEFGetHeader(TNEF, &prchind, &pixels) == 0) {
    DEBUG2(TNEF->Debug, 2, "Header says type=0x%X, size=%u", prchind, pixels);
    DEBUG2(TNEF->Debug, 2, "Header says type=%u, size=%u", prchind, pixels);
    pixel = calloc(pixels, sizeof(BYTE));
    ALLOCCHECK(pixel);
    if (TNEFRawRead(TNEF, pixel, pixels, &string) < 0) {
      printf("ERROR: Unable to read data.\n");
      if (TNEF->IO.CloseProc != NULL) {
        TNEF->IO.CloseProc(&TNEF->IO);
      }
      free(pixel);
      return YTNEF_ERROR_READING_DATA;
    }
    if (TNEFRawRead(TNEF, (BYTE *)&checksum, 2, NULL) < 0) {
      printf("ERROR: Unable to read checksum.\n");
      if (TNEF->IO.CloseProc != NULL) {
        TNEF->IO.CloseProc(&TNEF->IO);
      }
      free(pixel);
      return YTNEF_ERROR_READING_DATA;
    }
    checksum = SwapWord((BYTE *)&checksum, sizeof(WORD));
    if (checksum != string) {
      printf("ERROR: Checksum mismatch. Data corruption?:\n");
      if (TNEF->IO.CloseProc != NULL) {
        TNEF->IO.CloseProc(&TNEF->IO);
      }
      free(pixel);
      return YTNEF_BAD_CHECKSUM;
    }
    for (i = 0; i < (sizeof(TNEFList) / sizeof(TNEFHandler)); i++) {
      if (TNEFList[i].id == prchind) {
        if (TNEFList[i].signature != NULL) {
          if (TNEFList[i].signature(TNEF, i, (char *)pixel, pixels) < 0) {
            free(pixel);
            if (TNEF->IO.CloseProc != NULL) {
              TNEF->IO.CloseProc(&TNEF->IO);
            }
            return YTNEF_ERROR_IN_HANDLER;
          } else { //  Found our handler and processed it.  now time to get out
                   //  break ; } } else { DEBUG2 ( TNEF -> Debug , 1 , "No
                   //  handler for %s: %u bytes" , TNEFList [ i ] . name ,
                   //  pixels ) ; } } } free ( pixel ) ; } if ( TNEF -> IO .
                   //  CloseProc != NULL ) { TNEF -> IO . CloseProc ( & TNEF ->
                   //  IO ) ; } return 0 ; }