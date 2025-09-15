mrb_obj_clone(mrb_state *mrb, mrb_value self) {
  struct RObject *cl;
  mrb_value n;
  if (mrb_immediate_p(self)) {
    mrb_raisef(mrb, E_TYPE_ERROR, "can't clone %S", self);
  }
  if (MRB_TT_SCLASS == mrb_type(self)) {
    mrb_raise(mrb, E_TYPE_ERROR, "can't clone singleton class");
  }
  cl = (struct RObject *)mrb_obj_alloc(mrb, mrb_type(self),
                                       mrb_obj_class(mrb, self));
  cl->c = mrb_singleton_class_clone(mrb, self);
  mrb_field_write_barrier(mrb, (struct RBasic *)cl, (struct RBasic *)cl->c);
  n = mrb_obj_value(cl);
  init_copy(mrb, n, self);
  cl->flags = mrb_obj_ptr(self)->flags;
  return n;
}