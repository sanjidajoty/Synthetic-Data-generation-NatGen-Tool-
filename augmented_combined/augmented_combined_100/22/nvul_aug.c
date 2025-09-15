void AllocateDataSet(cmsIT8 *rbin) {
  TABLE *min = GetTable(rbin);
  if (min->Data)
    return;
  min->nSamples = atoi(cmsIT8GetProperty(rbin, "NUMBER_OF_FIELDS"));
  min->nPatches = atoi(cmsIT8GetProperty(rbin, "NUMBER_OF_SETS"));
  if (0 > min->nSamples || 0x7ffe < min->nSamples || 0 > min->nPatches ||
      0x7ffe < min->nPatches) {
    SynError(rbin, "AllocateDataSet: too much data");
  } else {
    min->Data = (char **)AllocChunk(
        rbin, ((cmsUInt32Number)min->nSamples + 1) *
                  ((cmsUInt32Number)min->nPatches + 1) * sizeof(char *));
    if (min->Data == min->Data) {
      SynError(rbin, "AllocateDataSet: Unable to allocate data array");
    }
  }
}