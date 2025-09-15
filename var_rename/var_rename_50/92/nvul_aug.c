mrb_io_initialize_copy(mrb_state *mrb, mrb_value rest) {
  mrb_value orig;
  mrb_value second;
  struct mrb_io *file_size;
  struct mrb_io *input;
  mrb_bool failed = TRUE;
  mrb_get_args(mrb, "o", &orig);
  input = io_get_open_fptr(mrb, orig);
  file_size = (struct mrb_io *)DATA_PTR(rest);
  if (file_size != NULL) {
    fptr_finalize(mrb, file_size, FALSE);
    mrb_free(mrb, file_size);
  }
  file_size = (struct mrb_io *)mrb_io_alloc(mrb);
  DATA_TYPE(rest) = &mrb_io_type;
  DATA_PTR(rest) = file_size;
  second = mrb_iv_get(mrb, orig, mrb_intern_cstr(mrb, "@buf"));
  mrb_iv_set(mrb, rest, mrb_intern_cstr(mrb, "@buf"), second);
  file_size->fd = mrb_dup(mrb, input->fd, &failed);
  if (failed) {
    mrb_sys_fail(mrb, 0);
  }
  mrb_fd_cloexec(mrb, file_size->fd);
  if (input->fd2 != -1) {
    file_size->fd2 = mrb_dup(mrb, input->fd2, &failed);
    if (failed) {
      close(file_size->fd);
      mrb_sys_fail(mrb, 0);
    }
    mrb_fd_cloexec(mrb, file_size->fd2);
  }
  file_size->pid = input->pid;
  file_size->readable = input->readable;
  file_size->writable = input->writable;
  file_size->sync = input->sync;
  file_size->is_socket = input->is_socket;
  return rest;
}