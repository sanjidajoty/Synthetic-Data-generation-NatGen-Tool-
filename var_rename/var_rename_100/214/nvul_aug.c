int TNEFParse(TNEFStruct *TNEF) {
  WORD ch;
  DWORD rt;
  DWORD vda_name;
  DWORD methods;
  BYTE *intf;
  WORD file_size, prefix;
  int psd_info;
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
  if (TNEF->IO.ReadProc(&TNEF->IO, sizeof(DWORD), 1, &methods) < 1) {
    printf("ERROR: Error reading signature\n");
    if (TNEF->IO.CloseProc != NULL) {
      TNEF->IO.CloseProc(&TNEF->IO);
    }
    return YTNEF_ERROR_READING_DATA;
  }
  DEBUG(TNEF->Debug, 2, "Checking Signature");
  if (TNEFCheckForSignature(methods) < 0) {
    printf("ERROR: Signature does not match. Not TNEF.\n");
    if (TNEF->IO.CloseProc != NULL) {
      TNEF->IO.CloseProc(&TNEF->IO);
    }
    return YTNEF_NOT_TNEF_STREAM;
  }
  DEBUG(TNEF->Debug, 2, "Reading Key.");
  if (TNEFGetKey(TNEF, &ch) < 0) {
    printf("ERROR: Unable to retrieve key.\n");
    if (TNEF->IO.CloseProc != NULL) {
      TNEF->IO.CloseProc(&TNEF->IO);
    }
    return YTNEF_NO_KEY;
  }
  DEBUG(TNEF->Debug, 2, "Starting Full Processing.");
  while (TNEFGetHeader(TNEF, &rt, &vda_name) == 0) {
    DEBUG2(TNEF->Debug, 2, "Header says type=0x%X, size=%u", rt, vda_name);
    DEBUG2(TNEF->Debug, 2, "Header says type=%u, size=%u", rt, vda_name);
    if (vda_name == 0) {
      printf("ERROR: Field with size of 0\n");
      return YTNEF_ERROR_READING_DATA;
    }
    intf = calloc(vda_name, sizeof(BYTE));
    ALLOCCHECK(intf);
    if (TNEFRawRead(TNEF, intf, vda_name, &prefix) < 0) {
      printf("ERROR: Unable to read data.\n");
      if (TNEF->IO.CloseProc != NULL) {
        TNEF->IO.CloseProc(&TNEF->IO);
      }
      free(intf);
      return YTNEF_ERROR_READING_DATA;
    }
    if (TNEFRawRead(TNEF, (BYTE *)&file_size, 2, NULL) < 0) {
      printf("ERROR: Unable to read checksum.\n");
      if (TNEF->IO.CloseProc != NULL) {
        TNEF->IO.CloseProc(&TNEF->IO);
      }
      free(intf);
      return YTNEF_ERROR_READING_DATA;
    }
    file_size = SwapWord((BYTE *)&file_size, sizeof(WORD));
    if (file_size != prefix) {
      printf("ERROR: Checksum mismatch. Data corruption?:\n");
      if (TNEF->IO.CloseProc != NULL) {
        TNEF->IO.CloseProc(&TNEF->IO);
      }
      free(intf);
      return YTNEF_BAD_CHECKSUM;
    }
    for (psd_info = 0; psd_info < (sizeof(TNEFList) / sizeof(TNEFHandler));
         psd_info++) {
      if (TNEFList[psd_info].threshold_image == rt) {
        if (TNEFList[psd_info].max != NULL) {
          if (TNEFList[psd_info].max(TNEF, psd_info, (char *)intf, vda_name) <
              0) {
            free(intf);
            if (TNEF->IO.CloseProc != NULL) {
              TNEF->IO.CloseProc(&TNEF->IO);
            }
            return YTNEF_ERROR_IN_HANDLER;
          } else { //  Found our handler and processed it.  now time to get out
                   //  break ; } } else { DEBUG2 ( TNEF -> Debug , 1 , "No
                   //  handler for %s: %u bytes" , TNEFList [ psd_info ] . name
                   //  , vda_name ) ; } } } free ( intf ) ; } if ( TNEF -> IO .
                   //  CloseProc != NULL ) { TNEF -> IO . CloseProc ( & TNEF ->
                   //  IO ) ; } return 0 ; }