mrb_obj_clone(mrb_state *mrb, mrb_value self) {
  struct RObject *host_call;
  mrb_value offsets;
  if (mrb_immediate_p(self)) {
    mrb_raisef(mrb, E_TYPE_ERROR, "can't clone %S", self);
  }
  if (mrb_type(self) == MRB_TT_SCLASS) {
    mrb_raise(mrb, E_TYPE_ERROR, "can't clone singleton class");
  }
  host_call = (struct RObject *)mrb_obj_alloc(mrb, mrb_type(self),
                                              mrb_obj_class(mrb, self));
  host_call->c = mrb_singleton_class_clone(mrb, self);
  mrb_field_write_barrier(mrb, (struct RBasic *)host_call,
                          (struct RBasic *)host_call->c);
  offsets = mrb_obj_value(host_call);
  init_copy(mrb, offsets, self);
  host_call->flags |= mrb_obj_ptr(self)->flags & MRB_FLAG_IS_FROZEN;
  return offsets;
}