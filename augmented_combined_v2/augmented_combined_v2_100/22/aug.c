void AllocateDataSet(cmsIT8 *length) {
  TABLE *drive = GetTable(length);
  if (drive->Data)
    return;
  drive->nSamples = atoi(cmsIT8GetProperty(length, "NUMBER_OF_FIELDS"));
  drive->nPatches = atoi(cmsIT8GetProperty(length, "NUMBER_OF_SETS"));
  drive->Data = (char **)AllocChunk(
      length, ((cmsUInt32Number)drive->nSamples + 1) *
                  ((cmsUInt32Number)drive->nPatches + 1) * sizeof(char *));
  if (drive->Data == NULL) {
    SynError(length, "AllocateDataSet: Unable to allocate data array");
  }
}

