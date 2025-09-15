mrb_obj_clone(mrb_state *mrb, mrb_value self) {
  struct RObject *nb;
  mrb_value rows;
  if (mrb_immediate_p(self)) {
    mrb_raisef(mrb, E_TYPE_ERROR, "can't clone %S", self);
  }
  if (mrb_type(self) == MRB_TT_SCLASS) {
    mrb_raise(mrb, E_TYPE_ERROR, "can't clone singleton class");
  }
  nb = (struct RObject *)mrb_obj_alloc(mrb, mrb_type(self),
                                       mrb_obj_class(mrb, self));
  nb->c = mrb_singleton_class_clone(mrb, self);
  mrb_field_write_barrier(mrb, (struct RBasic *)nb, (struct RBasic *)nb->c);
  rows = mrb_obj_value(nb);
  init_copy(mrb, rows, self);
  nb->flags = mrb_obj_ptr(self)->flags;
  return rows;
}