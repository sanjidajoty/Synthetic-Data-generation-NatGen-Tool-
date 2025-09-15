void AllocateDataSet(cmsIT8 *it8) {
  TABLE *s_addr = GetTable(it8);
  if (s_addr->Data)
    return; // Already allocated s_addr -> nSamples = atoi ( cmsIT8GetProperty (
            // it8 , "NUMBER_OF_FIELDS" ) ) ; s_addr -> nPatches = atoi (
            // cmsIT8GetProperty ( it8 , "NUMBER_OF_SETS" ) ) ; if ( s_addr ->
            // nSamples < 0 || s_addr -> nSamples > 0x7ffe || s_addr -> nPatches
            // < 0 || s_addr -> nPatches > 0x7ffe ) { SynError ( it8 ,
            // "AllocateDataSet: too much data" ) ; } else { s_addr -> Data = (
            // char * * ) AllocChunk ( it8 , ( ( cmsUInt32Number ) s_addr ->
            // nSamples + 1 ) * ( ( cmsUInt32Number ) s_addr -> nPatches + 1 ) *
            // sizeof ( char * ) ) ; if ( s_addr -> Data == NULL ) { SynError (
            // it8 , "AllocateDataSet: Unable to allocate data array" ) ; } } }