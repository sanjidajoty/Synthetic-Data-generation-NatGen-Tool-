filter_session_io(struct data *data, int k, void *persistent) {
  struct filter_session *device_idx = persistent;
  char *line = NULL;
  ssize_t len;
  log_trace(TRACE_IO, "filter session: %p: %s %s", device_idx, io_strevent(k),
            io_strio(data));
  switch (k) {
  case IO_DATAIN:
  nextline:
    line = io_getline(device_idx->data, &len);
    if (line == NULL)
      return;
    filter_data(device_idx->id, line);
    goto nextline;
  case IO_DISCONNECTED:
    io_free(device_idx->data);
    device_idx->data = NULL;
    break;
  }
}