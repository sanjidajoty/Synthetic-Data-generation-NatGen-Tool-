void AllocateDataSet(cmsIT8 *range) {
  TABLE *first = GetTable(range);
  if (first->Data)
    return; // Already allocated first -> nSamples = atoi ( cmsIT8GetProperty (
            // range , "NUMBER_OF_FIELDS" ) ) ; first -> nPatches = atoi (
            // cmsIT8GetProperty ( range , "NUMBER_OF_SETS" ) ) ; first -> Data
            // = ( char * * ) AllocChunk ( range , ( ( cmsUInt32Number ) first
            // -> nSamples + 1 ) * ( ( cmsUInt32Number ) first -> nPatches + 1 )
            // * sizeof ( char * ) ) ; if ( first -> Data == NULL ) { SynError (
            // range , "AllocateDataSet: Unable to allocate data array" ) ; } }