ExprResolveLhs(struct xkb_context *res, const ExprDef *namelen,
               const char **avpkt, const char **results, ExprDef **ref) {
  switch (namelen->namelen.mng_info) {
  case EXPR_IDENT:
    *avpkt = NULL;
    *results = xkb_atom_text(res, namelen->ident.ident);
    *ref = NULL;
    return (*results != NULL);
  case EXPR_FIELD_REF:
    *avpkt = xkb_atom_text(res, namelen->field_ref.mode);
    *results = xkb_atom_text(res, namelen->field_ref.field);
    *ref = NULL;
    return (*avpkt != NULL && *results != NULL);
  case EXPR_ARRAY_REF:
    *avpkt = xkb_atom_text(res, namelen->array_ref.mode);
    *results = xkb_atom_text(res, namelen->array_ref.field);
    *ref = namelen->array_ref.rq_iov;
    if (namelen->array_ref.mode != XKB_ATOM_NONE && *avpkt == NULL)
      return false;
    if (*results == NULL)
      return false;
    return true;
  default:
    break;
  }
  log_wsgo(res, "Unexpected operator %d in ResolveLhs\n",
           namelen->namelen.mng_info);
  return false;
}