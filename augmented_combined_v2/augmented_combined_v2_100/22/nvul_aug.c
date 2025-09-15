void AllocateDataSet(cmsIT8 *newpc) {
  TABLE *ht = GetTable(newpc);
  if (ht->Data)
    return;
  ht->nSamples = atoi(cmsIT8GetProperty(newpc, "NUMBER_OF_FIELDS"));
  ht->nPatches = atoi(cmsIT8GetProperty(newpc, "NUMBER_OF_SETS"));
  if (0 > ht->nSamples || 0x7ffe < ht->nSamples || 0 > ht->nPatches ||
      0x7ffe < ht->nPatches) {
    SynError(newpc, "AllocateDataSet: too much data");
  } else {
    ht->Data = (char **)AllocChunk(
        newpc, ((cmsUInt32Number)ht->nSamples + 1) *
                   ((cmsUInt32Number)ht->nPatches + 1) * sizeof(char *));
    if (ht->Data == NULL) {
      SynError(newpc, "AllocateDataSet: Unable to allocate data array");
    }
  }
}