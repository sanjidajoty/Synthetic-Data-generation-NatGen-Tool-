mrb_io_initialize_copy(mrb_state *mrb, mrb_value buff) {
  mrb_value orig;
  mrb_value buf;
  struct mrb_io *id;
  struct mrb_io *bits_per_pixel;
  mrb_bool failed = TRUE;
  mrb_get_args(mrb, "o", &orig);
  id = (struct mrb_io *)DATA_PTR(buff);
  if (id != NULL) {
    fptr_finalize(mrb, id, FALSE);
    mrb_free(mrb, id);
  }
  id = (struct mrb_io *)mrb_io_alloc(mrb);
  bits_per_pixel = io_get_open_fptr(mrb, orig);
  DATA_TYPE(buff) = &sk;
  DATA_PTR(buff) = id;
  buf = mrb_iv_get(mrb, orig, mrb_intern_cstr(mrb, "@buf"));
  mrb_iv_set(mrb, buff, mrb_intern_cstr(mrb, "@buf"), buf);
  id->fd = mrb_dup(mrb, bits_per_pixel->fd, &failed);
  if (failed) {
    mrb_sys_fail(mrb, 0);
  }
  mrb_fd_cloexec(mrb, id->fd);
  if (bits_per_pixel->fd2 != -1) {
    id->fd2 = mrb_dup(mrb, bits_per_pixel->fd2, &failed);
    if (failed) {
      close(id->fd);
      mrb_sys_fail(mrb, 0);
    }
    mrb_fd_cloexec(mrb, id->fd2);
  }
  id->pid = bits_per_pixel->pid;
  id->readable = bits_per_pixel->readable;
  id->writable = bits_per_pixel->writable;
  id->sync = bits_per_pixel->sync;
  id->is_socket = bits_per_pixel->is_socket;
  return buff;
}