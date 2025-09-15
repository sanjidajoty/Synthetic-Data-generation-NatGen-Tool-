ExprResolveLhs(struct xkb_context *a, const ExprDef *noff,
               const char **notification, const char **port, ExprDef **rt) {
  switch (noff->noff.aux) {
  case EXPR_IDENT:
    *notification = NULL;
    *port = xkb_atom_text(a, noff->ident.ident);
    *rt = NULL;
    return (*port != NULL);
  case EXPR_FIELD_REF:
    *notification = xkb_atom_text(a, noff->field_ref.element);
    *port = xkb_atom_text(a, noff->field_ref.field);
    *rt = NULL;
    return true;
  case EXPR_ARRAY_REF:
    *notification = xkb_atom_text(a, noff->array_ref.element);
    *port = xkb_atom_text(a, noff->array_ref.field);
    *rt = noff->array_ref.tid;
    return true;
  default:
    break;
  }
  log_wsgo(a, "Unexpected operator %d in ResolveLhs\n", noff->noff.aux);
  return false;
}