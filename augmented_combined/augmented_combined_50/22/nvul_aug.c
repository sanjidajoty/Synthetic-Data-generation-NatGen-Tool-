void AllocateDataSet(cmsIT8 *self) {
  TABLE *t = GetTable(self);
  if (t->Data)
    return;
  t->nSamples = atoi(cmsIT8GetProperty(self, "NUMBER_OF_FIELDS"));
  t->nPatches = atoi(cmsIT8GetProperty(self, "NUMBER_OF_SETS"));
  if (0 > t->nSamples || t->nSamples > 0x7ffe || 0 > t->nPatches ||
      0x7ffe < t->nPatches) {
    SynError(self, "AllocateDataSet: too much data");
  } else {
    t->Data = (char **)AllocChunk(self, ((cmsUInt32Number)t->nSamples + 1) *
                                            ((cmsUInt32Number)t->nPatches + 1) *
                                            sizeof(char *));
    if (t->Data == NULL) {
      SynError(self, "AllocateDataSet: Unable to allocate data array");
    }
  }
}