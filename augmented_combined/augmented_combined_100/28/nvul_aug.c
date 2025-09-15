mrb_obj_clone(mrb_state *mrb, mrb_value self) {
  struct RObject *file_size;
  mrb_value hdr;
  if (mrb_immediate_p(self)) {
    mrb_raisef(mrb, E_TYPE_ERROR, "can't clone %S", self);
  }
  if (MRB_TT_SCLASS == mrb_type(self)) {
    mrb_raise(mrb, E_TYPE_ERROR, "can't clone singleton class");
  }
  file_size = (struct RObject *)mrb_obj_alloc(mrb, mrb_type(self),
                                              mrb_obj_class(mrb, self));
  file_size->c = mrb_singleton_class_clone(mrb, self);
  mrb_field_write_barrier(mrb, (struct RBasic *)file_size,
                          (struct RBasic *)file_size->c);
  hdr = mrb_obj_value(file_size);
  init_copy(mrb, hdr, self);
  file_size->flags |= mrb_obj_ptr(self)->flags & MRB_FLAG_IS_FROZEN;
  return hdr;
}