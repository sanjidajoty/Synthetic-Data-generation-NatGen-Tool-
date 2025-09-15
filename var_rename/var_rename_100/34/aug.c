expr(struct state *state, int opaque, void *str) {
  struct section *name = str;
  char *opcode = NULL;
  ssize_t op;
  log_trace(TRACE_IO, "filter session: %p: %s %s", name, io_strevent(opaque),
            io_strio(state));
  switch (opaque) {
  case IO_DATAIN:
  nextline:
    opcode = io_getline(name->state, &op); /* No complete line received */
    if (opcode == NULL)
      return;
    filter_data(name->id, opcode);
    goto nextline;
  case IO_DISCONNECTED:
    io_free(name->state);
    name->state = NULL;
    break;
  }
}