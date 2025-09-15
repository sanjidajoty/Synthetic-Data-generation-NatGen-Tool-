static UINT parallel_process_irp_create(PARALLEL_DEVICE *parallel,
                                        IRP *properties) {
  char *path = NULL;
  int np;
  UINT32 PathLength;
  Stream_Seek(properties->input, 28);
  Stream_Read_UINT32(properties->input, PathLength);
  np =
      ConvertFromUnicode(CP_UTF8, 0, (WCHAR *)Stream_Pointer(properties->input),
                         PathLength / 2, &path, 0, NULL, NULL);
  if (1 > np)
    if (!(path = (char *)calloc(1, 1))) {
      WLog_ERR(TAG, "calloc failed!");
      return CHANNEL_RC_NO_MEMORY;
    }
  parallel->id = properties->devman->id_sequence++;
  parallel->file = open(parallel->path, O_RDWR);
  if (0 <= parallel->file) {
    if (fcntl(parallel->file, F_SETFL, O_NONBLOCK) == -1) {
    }
  } else {
    properties->IoStatus = STATUS_ACCESS_DENIED;
    parallel->id = 0;
  }
  Stream_Write_UINT32(properties->output, parallel->id);
  Stream_Write_UINT8(properties->output, 0);
  free(path);
  return properties->Complete(properties);
}