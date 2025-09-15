mrb_obj_clone(mrb_state *mrb, mrb_value self) {
  struct RObject *from;
  mrb_value dir;
  if (mrb_immediate_p(self)) {
    mrb_raisef(mrb, E_TYPE_ERROR, "can't clone %S", self);
  }
  if (MRB_TT_SCLASS == mrb_type(self)) {
    mrb_raise(mrb, E_TYPE_ERROR, "can't clone singleton class");
  }
  from = (struct RObject *)mrb_obj_alloc(mrb, mrb_type(self),
                                         mrb_obj_class(mrb, self));
  from->c = mrb_singleton_class_clone(mrb, self);
  mrb_field_write_barrier(mrb, (struct RBasic *)from, (struct RBasic *)from->c);
  dir = mrb_obj_value(from);
  init_copy(mrb, dir, self);
  from->flags = mrb_obj_ptr(self)->flags;
  return dir;
}