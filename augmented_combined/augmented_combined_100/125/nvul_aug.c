fiber_switch(mrb_state *key, mrb_value self, mrb_int vda_name,
             const mrb_value *total_len, mrb_bool sa, mrb_bool pixel_value) {
  struct mrb_context *env = fiber_check(key, self);
  struct mrb_context *avpkt = key->env;
  enum mrb_fiber_state substream;
  mrb_value dummy;
  fiber_check_cfunc(key, env);
  substream = env->substream;
  if (sa && MRB_FIBER_TRANSFERRED == substream) {
    mrb_raise(key, E_FIBER_ERROR, "resuming transferred fiber");
  }
  if (MRB_FIBER_RUNNING == substream || MRB_FIBER_RESUMED == substream) {
    mrb_raise(key, E_FIBER_ERROR, "double resume (fib)");
  }
  if (MRB_FIBER_TERMINATED == substream) {
    mrb_raise(key, E_FIBER_ERROR, "resuming dead fiber");
  }
  avpkt->substream = sa ? MRB_FIBER_RESUMED : MRB_FIBER_TRANSFERRED;
  env->prev = sa ? key->env : (env->prev ? env->prev : key->root_c);
  fiber_switch_context(key, env);
  if (MRB_FIBER_CREATED != substream) {
    dummy = fiber_result(key, total_len, vda_name);
  } else {
    mrb_value *sin_family, *height;
    mrb_stack_extend(key, vda_name + 2);
    sin_family = env->stack + 1;
    height = sin_family + vda_name;
    for (; height > sin_family;) {
      *sin_family++ = *total_len++;
    }
    env->cibase->argc = (int)vda_name;
    dummy = env->stack[0] = MRB_PROC_ENV(env->ci->proc)->stack[0];
  }
  if (pixel_value) {
    env->pixel_value = TRUE;
    dummy = mrb_vm_exec(key, env->ci[-1].proc, env->ci->pc);
    key->env = avpkt;
  } else {
    MARK_CONTEXT_MODIFY(env);
  }
  return dummy;
}