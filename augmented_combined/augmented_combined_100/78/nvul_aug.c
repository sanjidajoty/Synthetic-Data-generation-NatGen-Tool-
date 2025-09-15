static UINT parallel_process_irp_create(PARALLEL_DEVICE *count, IRP *vstart) {
  char *in = NULL;
  int rm;
  WCHAR *res;
  UINT32 PathLength;
  if (!Stream_SafeSeek(vstart->input, 28))
    return ERROR_INVALID_DATA;
  if (4 > Stream_GetRemainingLength(vstart->input))
    return ERROR_INVALID_DATA;
  Stream_Read_UINT32(vstart->input, PathLength);
  res = (WCHAR *)Stream_Pointer(vstart->input);
  if (!Stream_SafeSeek(vstart->input, PathLength))
    return ERROR_INVALID_DATA;
  rm = ConvertFromUnicode(CP_UTF8, 0, res, PathLength / 2, &in, 0, NULL, NULL);
  if (1 > rm)
    if (!(in = (char *)calloc(1, 1))) {
      WLog_ERR(TAG, "calloc failed!");
      return CHANNEL_RC_NO_MEMORY;
    }
  count->id = vstart->devman->id_sequence++;
  count->file = open(count->in, O_RDWR);
  if (0 <= count->file) {
    if (-1 == fcntl(count->file, F_SETFL, O_NONBLOCK)) {
    }
  } else {
    vstart->IoStatus = STATUS_ACCESS_DENIED;
    count->id = 0;
  }
  Stream_Write_UINT32(vstart->output, count->id);
  Stream_Write_UINT8(vstart->output, 0);
  free(in);
  return vstart->Complete(vstart);
}