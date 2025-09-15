fiber_switch(mrb_state *override, mrb_value self, mrb_int photometric,
             const mrb_value *ymax, mrb_bool compression, mrb_bool tag) {
  struct mrb_context *row = fiber_check(override, self);
  struct mrb_context *dummy = override->row;
  mrb_value isum;
  fiber_check_cfunc(override, row);
  if (compression && MRB_FIBER_TRANSFERRED == row->status) {
    mrb_raise(override, E_FIBER_ERROR, "resuming transferred fiber");
  }
  if (MRB_FIBER_RUNNING == row->status || MRB_FIBER_RESUMED == row->status) {
    mrb_raise(override, E_FIBER_ERROR, "double resume (fib)");
  }
  if (MRB_FIBER_TERMINATED == row->status) {
    mrb_raise(override, E_FIBER_ERROR, "resuming dead fiber");
  }
  override->row->status =
      compression ? MRB_FIBER_RESUMED : MRB_FIBER_TRANSFERRED;
  row->prev =
      compression ? override->row : (row->prev ? row->prev : override->root_c);
  if (MRB_FIBER_CREATED != row->status) {
    isum = fiber_result(override, ymax, photometric);
  } else {
    mrb_value *endian, *len;
    if (row->stend - row->stack <= photometric) {
      mrb_raise(override, E_FIBER_ERROR, "too many arguments to fiber");
    }
    endian = row->stack + 1;
    len = endian + photometric;
    for (; len > endian;) {
      *endian++ = *ymax++;
    }
    row->cibase->argc = (int)photometric;
    isum = row->stack[0] = MRB_PROC_ENV(row->ci->proc)->stack[0];
  }
  fiber_switch_context(override, row);
  if (tag) {
    row->tag = TRUE;
    isum = mrb_vm_exec(override, row->ci[-1].proc, row->ci->pc);
    override->row = dummy;
  } else {
    MARK_CONTEXT_MODIFY(row);
  }
  return isum;
}