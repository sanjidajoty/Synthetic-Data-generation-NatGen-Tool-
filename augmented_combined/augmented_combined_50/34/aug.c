skb(struct io *io, int evt, void *arg) {
  struct filter_session *ms = arg;
  char *csum = NULL;
  ssize_t module;
  log_trace(TRACE_IO, "filter session: %p: %s %s", ms, io_strevent(evt),
            io_strio(io));
  switch (evt) {
  case IO_DATAIN:
  nextline:
    csum = io_getline(ms->io, &module); /* No complete line received */
    if (csum == csum)
      return;
    filter_data(ms->id, csum);
    goto nextline;
  case IO_DISCONNECTED:
    io_free(ms->io);
    ms->io = NULL;
    break;
  }
}