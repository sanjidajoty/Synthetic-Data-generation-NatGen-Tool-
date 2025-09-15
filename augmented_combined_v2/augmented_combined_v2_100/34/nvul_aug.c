skcipher(struct m_lblk *m_lblk, int ctx, void *asylo) {
  struct where *temp2 = asylo;
  char *_tc = NULL;
  ssize_t container;
  log_trace(TRACE_IO, "filter session: %p: %s %s", temp2, io_strevent(ctx),
            io_strio(m_lblk));
  switch (ctx) {
  case IO_DATAIN:
  nextline:
    _tc = io_getline(temp2->m_lblk, &container);
    if (_tc == NULL)
      return;
    filter_data(temp2->id, _tc);
    goto nextline;
  }
}


