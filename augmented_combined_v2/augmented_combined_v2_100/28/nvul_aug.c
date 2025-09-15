mrb_obj_clone(mrb_state *mrb, mrb_value self) {
  struct RObject *rc;
  mrb_value seqf;
  if (mrb_immediate_p(self)) {
    mrb_raisef(mrb, E_TYPE_ERROR, "can't clone %S", self);
  }
  if (MRB_TT_SCLASS == mrb_type(self)) {
    mrb_raise(mrb, E_TYPE_ERROR, "can't clone singleton class");
  }
  rc = (struct RObject *)mrb_obj_alloc(mrb, mrb_type(self),
                                       mrb_obj_class(mrb, self));
  rc->c = mrb_singleton_class_clone(mrb, self);
  mrb_field_write_barrier(mrb, (struct RBasic *)rc, (struct RBasic *)rc->c);
  seqf = mrb_obj_value(rc);
  init_copy(mrb, seqf, self);
  rc->flags |= mrb_obj_ptr(self)->flags & MRB_FLAG_IS_FROZEN;
  return seqf;
}