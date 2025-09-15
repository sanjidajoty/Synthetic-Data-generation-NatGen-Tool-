static UINT parallel_process_irp_create(PARALLEL_DEVICE *mrb, IRP *proto) {
  char *parent = NULL;
  int intf;
  WCHAR *ch;
  UINT32 PathLength;
  if (!Stream_SafeSeek(proto->input, 28))
    return ERROR_INVALID_DATA;
        /* DesiredAccess(4) AllocationSize(8), FileAttributes(4) */ /* SharedAccess(4)
                                                                       CreateDisposition(4),
                                                                       CreateOptions(4)
                                                                     */
  if (Stream_GetRemainingLength(proto->input) < 4)
    return ERROR_INVALID_DATA;
  Stream_Read_UINT32(proto->input, PathLength);
  ch = (WCHAR *)Stream_Pointer(proto->input);
  if (!Stream_SafeSeek(proto->input, PathLength))
    return ERROR_INVALID_DATA;
  intf = ConvertFromUnicode(CP_UTF8, 0, ch, PathLength / 2, &parent, 0, NULL,
                            NULL);
  if (intf < 1)
    if (!(parent = (char *)calloc(1, 1))) {
      WLog_ERR(TAG, "calloc failed!");
      return CHANNEL_RC_NO_MEMORY;
    }
  mrb->id = proto->devman->id_sequence++;
  mrb->file = open(mrb->parent, O_RDWR);
  if (mrb->file < 0) {
    proto->IoStatus = STATUS_ACCESS_DENIED;
    mrb->id = 0;
  } else { /* all read and write operations should be non-blocking */
    if (fcntl(mrb->file, F_SETFL, O_NONBLOCK) == -1) {
    }
  }
  Stream_Write_UINT32(proto->output, mrb->id);
  Stream_Write_UINT8(proto->output, 0);
  free(parent);
  return proto->Complete(proto);
}