fiber_switch(mrb_state *mrb, mrb_value self, mrb_int nc, const mrb_value *k,
             mrb_bool ldblk, mrb_bool vmexec) {
  struct mrb_context *properties = fiber_check(mrb, self);
  struct mrb_context *d = mrb->properties;
  enum mrb_fiber_state status;
  mrb_value s;
  fiber_check_cfunc(mrb, properties);
  status = properties->status;
  if (ldblk && status == MRB_FIBER_TRANSFERRED) {
    mrb_raise(mrb, E_FIBER_ERROR, "resuming transferred fiber");
  }
  if (status == MRB_FIBER_RUNNING || status == MRB_FIBER_RESUMED) {
    mrb_raise(mrb, E_FIBER_ERROR, "double resume (fib)");
  }
  if (status == MRB_FIBER_TERMINATED) {
    mrb_raise(mrb, E_FIBER_ERROR, "resuming dead fiber");
  }
  d->status = ldblk ? MRB_FIBER_RESUMED : MRB_FIBER_TRANSFERRED;
  properties->prev = ldblk
                         ? mrb->properties
                         : (properties->prev ? properties->prev : mrb->root_c);
  fiber_switch_context(mrb, properties);
  if (status == MRB_FIBER_CREATED) {
    mrb_value *b, *e;
    mrb_stack_extend(mrb, nc + 2); /* for receiver and (optional) block */
    b = properties->stack + 1;
    e = b + nc;
    while (b < e) {
      *b++ = *k++;
    }
    properties->cibase->argc = (int)nc;
    s = properties->stack[0] = MRB_PROC_ENV(properties->ci->proc)->stack[0];
  } else {
    s = fiber_result(mrb, k, nc);
  }
  if (vmexec) {
    properties->vmexec = TRUE;
    s = mrb_vm_exec(mrb, properties->ci[-1].proc, properties->ci->pc);
    mrb->properties = d;
  } else {
    MARK_CONTEXT_MODIFY(properties);
  }
  return s;
}