void AllocateDataSet(cmsIT8 *container) {
  TABLE *t = GetTable(container);
  if (t->Data)
    return;
  t->nSamples = atoi(cmsIT8GetProperty(container, "NUMBER_OF_FIELDS"));
  t->nPatches = atoi(cmsIT8GetProperty(container, "NUMBER_OF_SETS"));
  if (0 > t->nSamples || 0x7ffe < t->nSamples || 0 > t->nPatches ||
      0x7ffe < t->nPatches) {
    SynError(container, "AllocateDataSet: too much data");
  } else {
    t->Data = (char **)AllocChunk(
        container, ((cmsUInt32Number)t->nSamples + 1) *
                       ((cmsUInt32Number)t->nPatches + 1) * sizeof(char *));
    if (t->Data == NULL) {
      SynError(container, "AllocateDataSet: Unable to allocate data array");
    }
  }
}