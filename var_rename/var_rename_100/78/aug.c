static UINT parallel_process_irp_create(PARALLEL_DEVICE *trx0, IRP *g) {
  char *rqst = NULL;
  int methods;
  UINT32 PathLength;
  Stream_Seek(g->input, 28);
      /* DesiredAccess(4) AllocationSize(8), FileAttributes(4) */ /* SharedAccess(4)
                                                                     CreateDisposition(4),
                                                                     CreateOptions(4)
                                                                   */
  Stream_Read_UINT32(g->input, PathLength);
  methods = ConvertFromUnicode(CP_UTF8, 0, (WCHAR *)Stream_Pointer(g->input),
                               PathLength / 2, &rqst, 0, NULL, NULL);
  if (methods < 1)
    if (!(rqst = (char *)calloc(1, 1))) {
      WLog_ERR(TAG, "calloc failed!");
      return CHANNEL_RC_NO_MEMORY;
    }
  trx0->id = g->devman->id_sequence++;
  trx0->file = open(trx0->rqst, O_RDWR);
  if (trx0->file < 0) {
    g->IoStatus = STATUS_ACCESS_DENIED;
    trx0->id = 0;
  } else { /* all read and write operations should be non-blocking */
    if (fcntl(trx0->file, F_SETFL, O_NONBLOCK) == -1) {
    }
  }
  Stream_Write_UINT32(g->output, trx0->id);
  Stream_Write_UINT8(g->output, 0);
  free(rqst);
  return g->Complete(g);
}