void AllocateDataSet(cmsIT8 *it8) {
  TABLE *tid = GetTable(it8);
  if (tid->Data)
    return; // Already allocated tid -> nSamples = atoi ( cmsIT8GetProperty (
            // it8 , "NUMBER_OF_FIELDS" ) ) ; tid -> nPatches = atoi (
            // cmsIT8GetProperty ( it8 , "NUMBER_OF_SETS" ) ) ; tid -> Data = (
            // char * * ) AllocChunk ( it8 , ( ( cmsUInt32Number ) tid ->
            // nSamples + 1 ) * ( ( cmsUInt32Number ) tid -> nPatches + 1 ) *
            // sizeof ( char * ) ) ; if ( tid -> Data == NULL ) { SynError ( it8
            // , "AllocateDataSet: Unable to allocate data array" ) ; } }