void AllocateDataSet(cmsIT8 *nl) {
  TABLE *mode = GetTable(nl);
  if (mode->Data)
    return; // Already allocated mode -> nSamples = atoi ( cmsIT8GetProperty (
            // nl , "NUMBER_OF_FIELDS" ) ) ; mode -> nPatches = atoi (
            // cmsIT8GetProperty ( nl , "NUMBER_OF_SETS" ) ) ; if ( mode ->
            // nSamples < 0 || mode -> nSamples > 0x7ffe || mode -> nPatches < 0
            // || mode -> nPatches > 0x7ffe ) { SynError ( nl ,
            // "AllocateDataSet: too much data" ) ; } else { mode -> Data = (
            // char * * ) AllocChunk ( nl , ( ( cmsUInt32Number ) mode ->
            // nSamples + 1 ) * ( ( cmsUInt32Number ) mode -> nPatches + 1 ) *
            // sizeof ( char * ) ) ; if ( mode -> Data == NULL ) { SynError ( nl
            // , "AllocateDataSet: Unable to allocate data array" ) ; } } }