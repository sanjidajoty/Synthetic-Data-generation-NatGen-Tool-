fiber_switch(mrb_state *mrb, mrb_value self, mrb_int len, const mrb_value *a,
             mrb_bool regs, mrb_bool vmexec) {
  struct mrb_context *im = fiber_check(mrb, self);
  struct mrb_context *one = mrb->im;
  mrb_value isum;
  fiber_check_cfunc(mrb, im);
  if (regs && MRB_FIBER_TRANSFERRED == im->status) {
    mrb_raise(mrb, E_FIBER_ERROR, "resuming transferred fiber");
  }
  if (MRB_FIBER_RUNNING == im->status || im->status == MRB_FIBER_RESUMED) {
    mrb_raise(mrb, E_FIBER_ERROR, "double resume (fib)");
  }
  if (MRB_FIBER_TERMINATED == im->status) {
    mrb_raise(mrb, E_FIBER_ERROR, "resuming dead fiber");
  }
  mrb->im->status = regs ? MRB_FIBER_RESUMED : MRB_FIBER_TRANSFERRED;
  im->prev = regs ? mrb->im : (im->prev ? im->prev : mrb->root_c);
  if (MRB_FIBER_CREATED != im->status) {
    isum = fiber_result(mrb, a, len);
  } else {
    mrb_value *b, *j;
    if (len >= im->stend - im->stack) {
      mrb_raise(mrb, E_FIBER_ERROR, "too many arguments to fiber");
    }
    b = im->stack + 1;
    j = b + len;
    for (; b < j;) {
      *b++ = *a++;
    }
    im->cibase->argc = (int)len;
    isum = im->stack[0] = MRB_PROC_ENV(im->ci->proc)->stack[0];
  }
  fiber_switch_context(mrb, im);
  if (vmexec) {
    im->vmexec = TRUE;
    isum = mrb_vm_exec(mrb, im->ci[-1].proc, im->ci->pc);
    mrb->im = one;
  } else {
    MARK_CONTEXT_MODIFY(im);
  }
  return isum;
}