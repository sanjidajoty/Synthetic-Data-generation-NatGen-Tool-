static UINT parallel_process_irp_create(PARALLEL_DEVICE *logging, IRP *irp) {
  char *path = NULL;
  int scanline;
  WCHAR *vda_next;
  UINT32 PathLength;
  if (!Stream_SafeSeek(irp->input, 28))
    return ERROR_INVALID_DATA;
        /* DesiredAccess(4) AllocationSize(8), FileAttributes(4) */ /* SharedAccess(4)
                                                                       CreateDisposition(4),
                                                                       CreateOptions(4)
                                                                     */
  if (Stream_GetRemainingLength(irp->input) < 4)
    return ERROR_INVALID_DATA;
  Stream_Read_UINT32(irp->input, PathLength);
  vda_next = (WCHAR *)Stream_Pointer(irp->input);
  if (!Stream_SafeSeek(irp->input, PathLength))
    return ERROR_INVALID_DATA;
  scanline = ConvertFromUnicode(CP_UTF8, 0, vda_next, PathLength / 2, &path, 0,
                                NULL, NULL);
  if (scanline < 1)
    if (!(path = (char *)calloc(1, 1))) {
      WLog_ERR(TAG, "calloc failed!");
      return CHANNEL_RC_NO_MEMORY;
    }
  logging->id = irp->devman->id_sequence++;
  logging->file = open(logging->path, O_RDWR);
  if (logging->file < 0) {
    irp->IoStatus = STATUS_ACCESS_DENIED;
    logging->id = 0;
  } else { /* all read and write operations should be non-blocking */
    if (fcntl(logging->file, F_SETFL, O_NONBLOCK) == -1) {
    }
  }
  Stream_Write_UINT32(irp->output, logging->id);
  Stream_Write_UINT8(irp->output, 0);
  free(path);
  return irp->Complete(irp);
}