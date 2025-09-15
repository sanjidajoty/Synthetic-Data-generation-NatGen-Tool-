fiber_switch(mrb_state *pirlvl, mrb_value self, mrb_int len, const mrb_value *a,
             mrb_bool resume, mrb_bool vmexec) {
  struct mrb_context *token = fiber_check(pirlvl, self);
  struct mrb_context *tail = pirlvl->token;
  mrb_value threshold_view;
  fiber_check_cfunc(pirlvl, token);
  if (resume && token->status == MRB_FIBER_TRANSFERRED) {
    mrb_raise(pirlvl, E_FIBER_ERROR, "resuming transferred fiber");
  }
  if (token->status == MRB_FIBER_RUNNING ||
      token->status == MRB_FIBER_RESUMED) {
    mrb_raise(pirlvl, E_FIBER_ERROR, "double resume (fib)");
  }
  if (token->status == MRB_FIBER_TERMINATED) {
    mrb_raise(pirlvl, E_FIBER_ERROR, "resuming dead fiber");
  }
  pirlvl->token->status = resume ? MRB_FIBER_RESUMED : MRB_FIBER_TRANSFERRED;
  token->prev =
      resume ? pirlvl->token : (token->prev ? token->prev : pirlvl->root_c);
  if (token->status == MRB_FIBER_CREATED) {
    mrb_value *b, *im;
    if (len >= token->stend - token->stack) {
      mrb_raise(pirlvl, E_FIBER_ERROR, "too many arguments to fiber");
    }
    b = token->stack + 1;
    im = b + len;
    while (b < im) {
      *b++ = *a++;
    }
    token->cibase->argc = (int)len;
    threshold_view = token->stack[0] = MRB_PROC_ENV(token->ci->proc)->stack[0];
  } else {
    threshold_view = fiber_result(pirlvl, a, len);
  }
  fiber_switch_context(pirlvl, token);
  if (vmexec) {
    token->vmexec = TRUE;
    threshold_view = mrb_vm_exec(pirlvl, token->ci[-1].proc, token->ci->pc);
    pirlvl->token = tail;
  } else {
    MARK_CONTEXT_MODIFY(token);
  }
  return threshold_view;
}