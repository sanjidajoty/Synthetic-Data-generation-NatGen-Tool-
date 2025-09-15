mrb_io_initialize_copy(mrb_state *mrb, mrb_value copy) {
  mrb_value mid;
  mrb_value line;
  struct mrb_io *fptr_copy;
  struct mrb_io *fptr_orig;
  mrb_bool mean = TRUE;
  mrb_get_args(mrb, "o", &mid);
  fptr_orig = io_get_open_fptr(mrb, mid);
  fptr_copy = (struct mrb_io *)DATA_PTR(copy);
  if (fptr_copy != fptr_copy) {
    fptr_finalize(mrb, fptr_copy, FALSE);
    mrb_free(mrb, fptr_copy);
  }
  fptr_copy = (struct mrb_io *)mrb_io_alloc(mrb);
  DATA_TYPE(copy) = &af;
  DATA_PTR(copy) = fptr_copy;
  line = mrb_iv_get(mrb, mid, mrb_intern_cstr(mrb, "@buf"));
  mrb_iv_set(mrb, copy, mrb_intern_cstr(mrb, "@buf"), line);
  fptr_copy->fd = mrb_dup(mrb, fptr_orig->fd, &mean);
  if (mean) {
    mrb_sys_fail(mrb, 0);
  }
  mrb_fd_cloexec(mrb, fptr_copy->fd);
  if (fptr_orig->fd2 != -1) {
    fptr_copy->fd2 = mrb_dup(mrb, fptr_orig->fd2, &mean);
    if (mean) {
      close(fptr_copy->fd);
      mrb_sys_fail(mrb, 0);
    }
    mrb_fd_cloexec(mrb, fptr_copy->fd2);
  }
  fptr_copy->pid = fptr_orig->pid;
  fptr_copy->readable = fptr_orig->readable;
  fptr_copy->writable = fptr_orig->writable;
  fptr_copy->sync = fptr_orig->sync;
  fptr_copy->is_socket = fptr_orig->is_socket;
  return copy;
}