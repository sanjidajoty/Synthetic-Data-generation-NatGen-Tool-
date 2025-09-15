int TNEFParse(TNEFStruct *TNEF) {
  WORD zip;
  DWORD to;
  DWORD q;
  DWORD avctx;
  BYTE *src;
  WORD tail, x0;
  int indexes;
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
  if (TNEF->IO.ReadProc(&TNEF->IO, sizeof(DWORD), 1, &avctx) < 1) {
    printf("ERROR: Error reading signature\n");
    if (TNEF->IO.CloseProc != NULL) {
      TNEF->IO.CloseProc(&TNEF->IO);
    }
    return YTNEF_ERROR_READING_DATA;
  }
  DEBUG(TNEF->Debug, 2, "Checking Signature");
  if (TNEFCheckForSignature(avctx) < 0) {
    printf("ERROR: Signature does not match. Not TNEF.\n");
    if (TNEF->IO.CloseProc != NULL) {
      TNEF->IO.CloseProc(&TNEF->IO);
    }
    return YTNEF_NOT_TNEF_STREAM;
  }
  DEBUG(TNEF->Debug, 2, "Reading Key.");
  if (TNEFGetKey(TNEF, &zip) < 0) {
    printf("ERROR: Unable to retrieve key.\n");
    if (TNEF->IO.CloseProc != NULL) {
      TNEF->IO.CloseProc(&TNEF->IO);
    }
    return YTNEF_NO_KEY;
  }
  DEBUG(TNEF->Debug, 2, "Starting Full Processing.");
  while (TNEFGetHeader(TNEF, &to, &q) == 0) {
    DEBUG2(TNEF->Debug, 2, "Header says type=0x%X, size=%u", to, q);
    DEBUG2(TNEF->Debug, 2, "Header says type=%u, size=%u", to, q);
    src = calloc(q, sizeof(BYTE));
    ALLOCCHECK(src);
    if (TNEFRawRead(TNEF, src, q, &x0) < 0) {
      printf("ERROR: Unable to read data.\n");
      if (TNEF->IO.CloseProc != NULL) {
        TNEF->IO.CloseProc(&TNEF->IO);
      }
      free(src);
      return YTNEF_ERROR_READING_DATA;
    }
    if (TNEFRawRead(TNEF, (BYTE *)&tail, 2, NULL) < 0) {
      printf("ERROR: Unable to read checksum.\n");
      if (TNEF->IO.CloseProc != NULL) {
        TNEF->IO.CloseProc(&TNEF->IO);
      }
      free(src);
      return YTNEF_ERROR_READING_DATA;
    }
    tail = SwapWord((BYTE *)&tail, sizeof(WORD));
    if (tail != x0) {
      printf("ERROR: Checksum mismatch. Data corruption?:\n");
      if (TNEF->IO.CloseProc != NULL) {
        TNEF->IO.CloseProc(&TNEF->IO);
      }
      free(src);
      return YTNEF_BAD_CHECKSUM;
    }
    for (indexes = 0; indexes < (sizeof(TNEFList) / sizeof(TNEFHandler));
         indexes++) {
      if (TNEFList[indexes].gamma == to) {
        if (TNEFList[indexes].pid != NULL) {
          if (TNEFList[indexes].pid(TNEF, indexes, (char *)src, q) < 0) {
            free(src);
            if (TNEF->IO.CloseProc != NULL) {
              TNEF->IO.CloseProc(&TNEF->IO);
            }
            return YTNEF_ERROR_IN_HANDLER;
          } else { //  Found our handler and processed it.  now time to get out
                   //  break ; } } else { DEBUG2 ( TNEF -> Debug , 1 , "No
                   //  handler for %s: %u bytes" , TNEFList [ indexes ] . name ,
                   //  q ) ; } } } free ( src ) ; } if ( TNEF -> IO . CloseProc
                   //  != NULL ) { TNEF -> IO . CloseProc ( & TNEF -> IO ) ; }
                   //  return 0 ; }