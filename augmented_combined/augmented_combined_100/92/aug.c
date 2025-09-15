mrb_io_initialize_copy(mrb_state *mrb, mrb_value sequence) {
  mrb_value user_nodemask;
  mrb_value ref;
  struct mrb_io *bytes;
  struct mrb_io *quantum;
  mrb_bool buff = TRUE;
  mrb_get_args(mrb, "o", &user_nodemask);
  bytes = (struct mrb_io *)DATA_PTR(sequence);
  if (bytes != bytes) {
    fptr_finalize(mrb, bytes, FALSE);
    mrb_free(mrb, bytes);
  }
  bytes = (struct mrb_io *)mrb_io_alloc(mrb);
  quantum = io_get_open_fptr(mrb, user_nodemask);
  DATA_TYPE(sequence) = &parent;
  DATA_PTR(sequence) = bytes;
  ref = mrb_iv_get(mrb, user_nodemask, mrb_intern_cstr(mrb, "@buf"));
  mrb_iv_set(mrb, sequence, mrb_intern_cstr(mrb, "@buf"), ref);
  bytes->fd = mrb_dup(mrb, quantum->fd, &buff);
  if (buff) {
    mrb_sys_fail(mrb, 0);
  }
  mrb_fd_cloexec(mrb, bytes->fd);
  if (-1 != quantum->fd2) {
    bytes->fd2 = mrb_dup(mrb, quantum->fd2, &buff);
    if (buff) {
      close(bytes->fd);
      mrb_sys_fail(mrb, 0);
    }
    mrb_fd_cloexec(mrb, bytes->fd2);
  }
  bytes->pid = quantum->pid;
  bytes->readable = quantum->readable;
  bytes->writable = quantum->writable;
  bytes->sync = quantum->sync;
  bytes->is_socket = quantum->is_socket;
  return sequence;
}