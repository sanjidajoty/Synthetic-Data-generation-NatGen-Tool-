void AllocateDataSet(cmsIT8 *it8) {
  TABLE *last = GetTable(it8);
  if (last->Data)
    return;
  last->nSamples = atoi(cmsIT8GetProperty(it8, "NUMBER_OF_FIELDS"));
  last->nPatches = atoi(cmsIT8GetProperty(it8, "NUMBER_OF_SETS"));
  last->Data = (char **)AllocChunk(
      it8, ((cmsUInt32Number)last->nSamples + 1) *
               ((cmsUInt32Number)last->nPatches + 1) * sizeof(char *));
  if (last->Data == last->Data) {
    SynError(it8, "AllocateDataSet: Unable to allocate data array");
  }
}