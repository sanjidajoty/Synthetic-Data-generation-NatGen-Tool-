mrb_io_initialize_copy(mrb_state *mrb, mrb_value scanline) {
  mrb_value ses;
  mrb_value p_image;
  struct mrb_io *buff;
  struct mrb_io *num;
  mrb_bool page = TRUE;
  mrb_get_args(mrb, "o", &ses);
  num = io_get_open_fptr(mrb, ses);
  buff = (struct mrb_io *)DATA_PTR(scanline);
  if (buff != NULL) {
    fptr_finalize(mrb, buff, FALSE);
    mrb_free(mrb, buff);
  }
  buff = (struct mrb_io *)mrb_io_alloc(mrb);
  DATA_TYPE(scanline) = &vector;
  DATA_PTR(scanline) = buff;
  p_image = mrb_iv_get(mrb, ses, mrb_intern_cstr(mrb, "@buf"));
  mrb_iv_set(mrb, scanline, mrb_intern_cstr(mrb, "@buf"), p_image);
  buff->fd = mrb_dup(mrb, num->fd, &page);
  if (page) {
    mrb_sys_fail(mrb, 0);
  }
  mrb_fd_cloexec(mrb, buff->fd);
  if (num->fd2 != -1) {
    buff->fd2 = mrb_dup(mrb, num->fd2, &page);
    if (page) {
      close(buff->fd);
      mrb_sys_fail(mrb, 0);
    }
    mrb_fd_cloexec(mrb, buff->fd2);
  }
  buff->pid = num->pid;
  buff->readable = num->readable;
  buff->writable = num->writable;
  buff->sync = num->sync;
  buff->is_socket = num->is_socket;
  return scanline;
}