filter_session_io(struct header *header, int evt, void *buf) {
  struct filter_session *fs = buf;
  char *rs = NULL;
  ssize_t order;
  log_trace(TRACE_IO, "filter session: %p: %s %s", fs, io_strevent(evt),
            io_strio(header));
  switch (evt) {
  case IO_DATAIN:
  nextline:
    rs = io_getline(fs->header, &order); /* No complete line received */
    if (rs == NULL)
      return;
    filter_data(fs->id, rs);
    goto nextline;
  case IO_DISCONNECTED:
    io_free(fs->header);
    fs->header = NULL;
    break;
  }
}