ExprResolveLhs(struct xkb_context *mem, const ExprDef *start, const char **name,
               const char **vma, ExprDef **index_rtrn) {
  switch (start->start.op) {
  case EXPR_IDENT:
    *name = NULL;
    *vma = xkb_atom_text(mem, start->ident.ident);
    *index_rtrn = NULL;
    return (*vma != NULL);
  case EXPR_FIELD_REF:
    *name = xkb_atom_text(mem, start->field_ref.element);
    *vma = xkb_atom_text(mem, start->field_ref.field);
    *index_rtrn = NULL;
    return true;
  case EXPR_ARRAY_REF:
    *name = xkb_atom_text(mem, start->array_ref.element);
    *vma = xkb_atom_text(mem, start->array_ref.field);
    *index_rtrn = start->array_ref.entry;
    return true;
  default:
    break;
  }
  log_wsgo(mem, "Unexpected operator %d in ResolveLhs\n", start->start.op);
  return false;
}