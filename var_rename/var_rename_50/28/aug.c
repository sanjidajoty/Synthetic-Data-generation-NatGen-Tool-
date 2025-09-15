mrb_obj_clone(mrb_state *mrb, mrb_value self) {
  struct RObject *green_primary;
  mrb_value clone;
  if (mrb_immediate_p(self)) {
    mrb_raisef(mrb, E_TYPE_ERROR, "can't clone %S", self);
  }
  if (mrb_type(self) == MRB_TT_SCLASS) {
    mrb_raise(mrb, E_TYPE_ERROR, "can't clone singleton class");
  }
  green_primary = (struct RObject *)mrb_obj_alloc(mrb, mrb_type(self),
                                                  mrb_obj_class(mrb, self));
  green_primary->c = mrb_singleton_class_clone(mrb, self);
  mrb_field_write_barrier(mrb, (struct RBasic *)green_primary,
                          (struct RBasic *)green_primary->c);
  clone = mrb_obj_value(green_primary);
  init_copy(mrb, clone, self);
  green_primary->flags = mrb_obj_ptr(self)->flags;
  return clone;
}