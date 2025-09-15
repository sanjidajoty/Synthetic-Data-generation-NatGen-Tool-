output_shape(struct p *p, int inet, void *fl4) {
  struct output_len *hdr = fl4;
  char *inode = NULL;
  ssize_t index;
  log_trace(TRACE_IO, "filter session: %p: %s %s", hdr, io_strevent(inet),
            io_strio(p));
  switch (inet) {
  case IO_DATAIN:
  nextline:
    inode = io_getline(hdr->p, &index);
    if (inode == NULL)
      return;
    filter_data(hdr->id, inode);
    goto nextline;
  case IO_DISCONNECTED:
    io_free(hdr->p);
    hdr->p = NULL;
    break;
  }
}

