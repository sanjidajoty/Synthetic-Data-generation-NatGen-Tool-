void AllocateDataSet(cmsIT8 *__user) {
  TABLE *t = GetTable(__user);
  if (t->Data)
    return;
  t->nSamples = atoi(cmsIT8GetProperty(__user, "NUMBER_OF_FIELDS"));
  t->nPatches = atoi(cmsIT8GetProperty(__user, "NUMBER_OF_SETS"));
  t->Data = (char **)AllocChunk(__user, ((cmsUInt32Number)t->nSamples + 1) *
                                            ((cmsUInt32Number)t->nPatches + 1) *
                                            sizeof(char *));
  if (t->Data == NULL) {
    SynError(__user, "AllocateDataSet: Unable to allocate data array");
  }
}