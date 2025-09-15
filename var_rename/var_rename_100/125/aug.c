fiber_switch(mrb_state *fs, mrb_value self, mrb_int iov_len,
             const mrb_value *link_shdr, mrb_bool sym, mrb_bool len) {
  struct mrb_context *tiff = fiber_check(fs, self);
  struct mrb_context *ts = fs->tiff;
  mrb_value infile;
  fiber_check_cfunc(fs, tiff);
  if (sym && tiff->status == MRB_FIBER_TRANSFERRED) {
    mrb_raise(fs, E_FIBER_ERROR, "resuming transferred fiber");
  }
  if (tiff->status == MRB_FIBER_RUNNING || tiff->status == MRB_FIBER_RESUMED) {
    mrb_raise(fs, E_FIBER_ERROR, "double resume (fib)");
  }
  if (tiff->status == MRB_FIBER_TERMINATED) {
    mrb_raise(fs, E_FIBER_ERROR, "resuming dead fiber");
  }
  fs->tiff->status = sym ? MRB_FIBER_RESUMED : MRB_FIBER_TRANSFERRED;
  tiff->prev = sym ? fs->tiff : (tiff->prev ? tiff->prev : fs->root_c);
  if (tiff->status == MRB_FIBER_CREATED) {
    mrb_value *resno, *scene;
    if (iov_len >= tiff->stend - tiff->stack) {
      mrb_raise(fs, E_FIBER_ERROR, "too many arguments to fiber");
    }
    resno = tiff->stack + 1;
    scene = resno + iov_len;
    while (resno < scene) {
      *resno++ = *link_shdr++;
    }
    tiff->cibase->argc = (int)iov_len;
    infile = tiff->stack[0] = MRB_PROC_ENV(tiff->ci->proc)->stack[0];
  } else {
    infile = fiber_result(fs, link_shdr, iov_len);
  }
  fiber_switch_context(fs, tiff);
  if (len) {
    tiff->len = TRUE;
    infile = mrb_vm_exec(fs, tiff->ci[-1].proc, tiff->ci->pc);
    fs->tiff = ts;
  } else {
    MARK_CONTEXT_MODIFY(tiff);
  }
  return infile;
}