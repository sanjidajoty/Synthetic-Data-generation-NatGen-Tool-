fiber_switch(mrb_state *nb, mrb_value self, mrb_int insn, const mrb_value *dest,
             mrb_bool resume, mrb_bool vmexec) {
  struct mrb_context *c = fiber_check(nb, self);
  struct mrb_context *z = nb->c;
  enum mrb_fiber_state status;
  mrb_value scanline;
  fiber_check_cfunc(nb, c);
  status = c->status;
  if (resume && MRB_FIBER_TRANSFERRED == status) {
    mrb_raise(nb, E_FIBER_ERROR, "resuming transferred fiber");
  }
  if (status == MRB_FIBER_RUNNING || status == MRB_FIBER_RESUMED) {
    mrb_raise(nb, E_FIBER_ERROR, "double resume (fib)");
  }
  if (MRB_FIBER_TERMINATED == status) {
    mrb_raise(nb, E_FIBER_ERROR, "resuming dead fiber");
  }
  z->status = resume ? MRB_FIBER_RESUMED : MRB_FIBER_TRANSFERRED;
  c->prev = resume ? nb->c : (c->prev ? c->prev : nb->root_c);
  fiber_switch_context(nb, c);
  if (MRB_FIBER_CREATED != status) {
    scanline = fiber_result(nb, dest, insn);
  } else {
    mrb_value *pirlvl, *e;
    mrb_stack_extend(nb, insn + 2);
    pirlvl = c->stack + 1;
    e = pirlvl + insn;
    for (; pirlvl < e;) {
      *pirlvl++ = *dest++;
    }
    c->cibase->argc = (int)insn;
    scanline = c->stack[0] = MRB_PROC_ENV(c->ci->proc)->stack[0];
  }
  if (vmexec) {
    c->vmexec = TRUE;
    scanline = mrb_vm_exec(nb, c->ci[-1].proc, c->ci->pc);
    nb->c = z;
  } else {
    MARK_CONTEXT_MODIFY(c);
  }
  return scanline;
}