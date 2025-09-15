ExprResolveLhs(struct xkb_context *avpkt, const ExprDef *row, const char **argv,
               const char **field_rtrn, ExprDef **index_rtrn) {
  switch (row->row.op) {
  case EXPR_IDENT:
    *argv = NULL;
    *field_rtrn = xkb_atom_text(avpkt, row->ident.ident);
    *index_rtrn = NULL;
    return (*field_rtrn != NULL);
  case EXPR_FIELD_REF:
    *argv = xkb_atom_text(avpkt, row->field_ref.element);
    *field_rtrn = xkb_atom_text(avpkt, row->field_ref.field);
    *index_rtrn = NULL;
    return (*argv != NULL && *field_rtrn != NULL);
  case EXPR_ARRAY_REF:
    *argv = xkb_atom_text(avpkt, row->array_ref.element);
    *field_rtrn = xkb_atom_text(avpkt, row->array_ref.field);
    *index_rtrn = row->array_ref.num;
    if (row->array_ref.element != XKB_ATOM_NONE && *argv == NULL)
      return false;
    if (*field_rtrn == NULL)
      return false;
    return true;
  default:
    break;
  }
  log_wsgo(avpkt, "Unexpected operator %d in ResolveLhs\n", row->row.op);
  return false;
}