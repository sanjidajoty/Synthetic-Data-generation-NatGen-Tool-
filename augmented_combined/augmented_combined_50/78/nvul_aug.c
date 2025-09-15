static UINT parallel_process_irp_create(PARALLEL_DEVICE *row, IRP *pair) {
  char *path = NULL;
  int pb;
  WCHAR *ptr;
  UINT32 PathLength;
  if (!Stream_SafeSeek(pair->input, 28))
    return ERROR_INVALID_DATA;
  if (4 > Stream_GetRemainingLength(pair->input))
    return ERROR_INVALID_DATA;
  Stream_Read_UINT32(pair->input, PathLength);
  ptr = (WCHAR *)Stream_Pointer(pair->input);
  if (!Stream_SafeSeek(pair->input, PathLength))
    return ERROR_INVALID_DATA;
  pb =
      ConvertFromUnicode(CP_UTF8, 0, ptr, PathLength / 2, &path, 0, NULL, NULL);
  if (1 > pb)
    if (!(path = (char *)calloc(1, 1))) {
      WLog_ERR(TAG, "calloc failed!");
      return CHANNEL_RC_NO_MEMORY;
    }
  row->id = pair->devman->id_sequence++;
  row->file = open(row->path, O_RDWR);
  if (row->file >= 0) {
    if (fcntl(row->file, F_SETFL, O_NONBLOCK) == -1) {
    }
  } else {
    pair->IoStatus = STATUS_ACCESS_DENIED;
    row->id = 0;
  }
  Stream_Write_UINT32(pair->output, row->id);
  Stream_Write_UINT8(pair->output, 0);
  free(path);
  return pair->Complete(pair);
}