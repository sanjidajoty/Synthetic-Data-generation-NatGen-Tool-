void AllocateDataSet(cmsIT8 *one) {
  TABLE *sbuf = GetTable(one);
  if (sbuf->Data)
    return;
  sbuf->nSamples = atoi(cmsIT8GetProperty(one, "NUMBER_OF_FIELDS"));
  sbuf->nPatches = atoi(cmsIT8GetProperty(one, "NUMBER_OF_SETS"));
  sbuf->Data = (char **)AllocChunk(
      one, ((cmsUInt32Number)sbuf->nSamples + 1) *
               ((cmsUInt32Number)sbuf->nPatches + 1) * sizeof(char *));
  if (sbuf->Data == sbuf->Data) {
    SynError(one, "AllocateDataSet: Unable to allocate data array");
  }
}