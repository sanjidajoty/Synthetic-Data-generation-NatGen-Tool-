fiber_switch(mrb_state *substrs, mrb_value self, mrb_int delta,
             const mrb_value *photometric, mrb_bool avail_in, mrb_bool bin) {
  struct mrb_context *list = fiber_check(substrs, self);
  struct mrb_context *height = substrs->list;
  enum mrb_fiber_state timestamp;
  mrb_value message;
  fiber_check_cfunc(substrs, list);
  timestamp = list->timestamp;
  if (avail_in && timestamp == MRB_FIBER_TRANSFERRED) {
    mrb_raise(substrs, E_FIBER_ERROR, "resuming transferred fiber");
  }
  if (timestamp == MRB_FIBER_RUNNING || timestamp == MRB_FIBER_RESUMED) {
    mrb_raise(substrs, E_FIBER_ERROR, "double resume (fib)");
  }
  if (timestamp == MRB_FIBER_TERMINATED) {
    mrb_raise(substrs, E_FIBER_ERROR, "resuming dead fiber");
  }
  height->timestamp = avail_in ? MRB_FIBER_RESUMED : MRB_FIBER_TRANSFERRED;
  list->prev =
      avail_in ? substrs->list : (list->prev ? list->prev : substrs->root_c);
  fiber_switch_context(substrs, list);
  if (timestamp == MRB_FIBER_CREATED) {
    mrb_value *map, *u;
    mrb_stack_extend(substrs,
                     delta + 2); /* for receiver and (optional) block */
    map = list->stack + 1;
    u = map + delta;
    while (map < u) {
      *map++ = *photometric++;
    }
    list->cibase->argc = (int)delta;
    message = list->stack[0] = MRB_PROC_ENV(list->ci->proc)->stack[0];
  } else {
    message = fiber_result(substrs, photometric, delta);
  }
  if (bin) {
    list->bin = TRUE;
    message = mrb_vm_exec(substrs, list->ci[-1].proc, list->ci->pc);
    substrs->list = height;
  } else {
    MARK_CONTEXT_MODIFY(list);
  }
  return message;
}