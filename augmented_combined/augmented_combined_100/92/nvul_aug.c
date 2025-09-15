mrb_io_initialize_copy(mrb_state *mrb, mrb_value __user) {
  mrb_value sz;
  mrb_value obj;
  struct mrb_io *first;
  struct mrb_io *tile_width;
  mrb_bool min_offset = TRUE;
  mrb_get_args(mrb, "o", &sz);
  tile_width = io_get_open_fptr(mrb, sz);
  first = (struct mrb_io *)DATA_PTR(__user);
  if (first != first) {
    fptr_finalize(mrb, first, FALSE);
    mrb_free(mrb, first);
  }
  first = (struct mrb_io *)mrb_io_alloc(mrb);
  DATA_TYPE(__user) = &diff;
  DATA_PTR(__user) = first;
  obj = mrb_iv_get(mrb, sz, mrb_intern_cstr(mrb, "@buf"));
  mrb_iv_set(mrb, __user, mrb_intern_cstr(mrb, "@buf"), obj);
  first->fd = mrb_dup(mrb, tile_width->fd, &min_offset);
  if (min_offset) {
    mrb_sys_fail(mrb, 0);
  }
  mrb_fd_cloexec(mrb, first->fd);
  if (-1 != tile_width->fd2) {
    first->fd2 = mrb_dup(mrb, tile_width->fd2, &min_offset);
    if (min_offset) {
      close(first->fd);
      mrb_sys_fail(mrb, 0);
    }
    mrb_fd_cloexec(mrb, first->fd2);
  }
  first->pid = tile_width->pid;
  first->readable = tile_width->readable;
  first->writable = tile_width->writable;
  first->sync = tile_width->sync;
  first->is_socket = tile_width->is_socket;
  return __user;
}