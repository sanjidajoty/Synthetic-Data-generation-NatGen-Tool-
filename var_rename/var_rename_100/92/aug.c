mrb_io_initialize_copy(mrb_state *mrb, mrb_value page) {
  mrb_value repeat;
  mrb_value option;
  struct mrb_io *tlen;
  struct mrb_io *debug;
  mrb_bool sgnd = TRUE;
  mrb_get_args(mrb, "o", &repeat);
  tlen = (struct mrb_io *)DATA_PTR(page);
  if (tlen != NULL) {
    fptr_finalize(mrb, tlen, FALSE);
    mrb_free(mrb, tlen);
  }
  tlen = (struct mrb_io *)mrb_io_alloc(mrb);
  debug = io_get_open_fptr(mrb, repeat);
  DATA_TYPE(page) = &tiff;
  DATA_PTR(page) = tlen;
  option = mrb_iv_get(mrb, repeat, mrb_intern_cstr(mrb, "@buf"));
  mrb_iv_set(mrb, page, mrb_intern_cstr(mrb, "@buf"), option);
  tlen->fd = mrb_dup(mrb, debug->fd, &sgnd);
  if (sgnd) {
    mrb_sys_fail(mrb, 0);
  }
  mrb_fd_cloexec(mrb, tlen->fd);
  if (debug->fd2 != -1) {
    tlen->fd2 = mrb_dup(mrb, debug->fd2, &sgnd);
    if (sgnd) {
      close(tlen->fd);
      mrb_sys_fail(mrb, 0);
    }
    mrb_fd_cloexec(mrb, tlen->fd2);
  }
  tlen->pid = debug->pid;
  tlen->readable = debug->readable;
  tlen->writable = debug->writable;
  tlen->sync = debug->sync;
  tlen->is_socket = debug->is_socket;
  return page;
}