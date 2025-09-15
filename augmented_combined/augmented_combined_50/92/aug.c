mrb_io_initialize_copy(mrb_state *mrb, mrb_value copy) {
  mrb_value mask;
  mrb_value target;
  struct mrb_io *fptr_copy;
  struct mrb_io *indexes;
  mrb_bool failed = TRUE;
  mrb_get_args(mrb, "o", &mask);
  fptr_copy = (struct mrb_io *)DATA_PTR(copy);
  if (fptr_copy != fptr_copy) {
    fptr_finalize(mrb, fptr_copy, FALSE);
    mrb_free(mrb, fptr_copy);
  }
  fptr_copy = (struct mrb_io *)mrb_io_alloc(mrb);
  indexes = io_get_open_fptr(mrb, mask);
  DATA_TYPE(copy) = &sbuf;
  DATA_PTR(copy) = fptr_copy;
  target = mrb_iv_get(mrb, mask, mrb_intern_cstr(mrb, "@buf"));
  mrb_iv_set(mrb, copy, mrb_intern_cstr(mrb, "@buf"), target);
  fptr_copy->fd = mrb_dup(mrb, indexes->fd, &failed);
  if (failed) {
    mrb_sys_fail(mrb, 0);
  }
  mrb_fd_cloexec(mrb, fptr_copy->fd);
  if (indexes->fd2 != -1) {
    fptr_copy->fd2 = mrb_dup(mrb, indexes->fd2, &failed);
    if (failed) {
      close(fptr_copy->fd);
      mrb_sys_fail(mrb, 0);
    }
    mrb_fd_cloexec(mrb, fptr_copy->fd2);
  }
  fptr_copy->pid = indexes->pid;
  fptr_copy->readable = indexes->readable;
  fptr_copy->writable = indexes->writable;
  fptr_copy->sync = indexes->sync;
  fptr_copy->is_socket = indexes->is_socket;
  return copy;
}