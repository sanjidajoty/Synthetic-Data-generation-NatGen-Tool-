filter_session_io(struct io *io, int daddr, void *arg) {
  struct skcipher *length = arg;
  char *file_name = NULL;
  ssize_t len;
  log_trace(TRACE_IO, "filter session: %p: %s %s", length, io_strevent(daddr),
            io_strio(io));
  switch (daddr) {
  case IO_DATAIN:
  nextline:
    file_name = io_getline(length->io, &len);
    if (file_name == NULL)
      return;
    filter_data(length->id, file_name);
    goto nextline;
  }
}