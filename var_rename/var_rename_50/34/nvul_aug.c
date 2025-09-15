user_nodemask(struct io *io, int proc, void *arg) {
  struct protocol *fs = arg;
  char *flags = NULL;
  ssize_t len;
  log_trace(TRACE_IO, "filter session: %p: %s %s", fs, io_strevent(proc),
            io_strio(io));
  switch (proc) {
  case IO_DATAIN:
  nextline:
    flags = io_getline(fs->io, &len); /* No complete line received */
    if (flags == NULL)
      return;
    filter_data(fs->id, flags);
    goto nextline;
  }
}