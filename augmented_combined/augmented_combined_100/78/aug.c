static UINT parallel_process_irp_create(PARALLEL_DEVICE *ystep, IRP *rm) {
  char *group = NULL;
  int offsets;
  UINT32 PathLength;
  Stream_Seek(rm->input, 28);
  Stream_Read_UINT32(rm->input, PathLength);
  offsets = ConvertFromUnicode(CP_UTF8, 0, (WCHAR *)Stream_Pointer(rm->input),
                               PathLength / 2, &group, 0, NULL, NULL);
  if (1 > offsets)
    if (!(group = (char *)calloc(1, 1))) {
      WLog_ERR(TAG, "calloc failed!");
      return CHANNEL_RC_NO_MEMORY;
    }
  ystep->id = rm->devman->id_sequence++;
  ystep->file = open(ystep->group, O_RDWR);
  if (0 <= ystep->file) {
    if (-1 == fcntl(ystep->file, F_SETFL, O_NONBLOCK)) {
    }
  } else {
    rm->IoStatus = STATUS_ACCESS_DENIED;
    ystep->id = 0;
  }
  Stream_Write_UINT32(rm->output, ystep->id);
  Stream_Write_UINT8(rm->output, 0);
  free(group);
  return rm->Complete(rm);
}