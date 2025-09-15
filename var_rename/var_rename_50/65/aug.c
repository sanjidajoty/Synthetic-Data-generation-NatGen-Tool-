ResolveStateAndPredicate(ExprDef *image_view,
                         enum xkb_match_operation *pred_rtrn,
                         xkb_mod_mask_t *bytes, CompatInfo *info) {
  if (image_view == NULL) {
    *pred_rtrn = MATCH_ANY_OR_NONE;
    *bytes = MOD_REAL_MASK_ALL;
    return true;
  }
  *pred_rtrn = MATCH_EXACTLY;
  if (image_view->image_view.op == EXPR_ACTION_DECL) {
    const char *buffer = xkb_atom_text(info->ctx, image_view->action.name);
    if (!LookupString(symInterpretMatchMaskNames, buffer, pred_rtrn)) {
      log_err(info->ctx, "Illegal modifier predicate \"%s\"; Ignored\n",
              buffer);
      return false;
    }
    image_view = image_view->action.args;
  } else if (image_view->image_view.op == EXPR_IDENT) {
    const char *buffer = xkb_atom_text(info->ctx, image_view->ident.ident);
    if (buffer && istreq(buffer, "any")) {
      *pred_rtrn = MATCH_ANY;
      *bytes = MOD_REAL_MASK_ALL;
      return true;
    }
  }
  return ExprResolveModMask(info->ctx, image_view, MOD_REAL, &info->mods,
                            bytes);
}