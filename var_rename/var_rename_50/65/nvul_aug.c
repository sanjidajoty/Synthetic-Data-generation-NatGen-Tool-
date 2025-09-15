ResolveStateAndPredicate(ExprDef *expr, enum xkb_match_operation *packet,
                         xkb_mod_mask_t *a, CompatInfo *info) {
  if (expr == NULL) {
    *packet = MATCH_ANY_OR_NONE;
    *a = MOD_REAL_MASK_ALL;
    return true;
  }
  *packet = MATCH_EXACTLY;
  if (expr->expr.op == EXPR_ACTION_DECL) {
    const char *pred_txt = xkb_atom_text(info->ctx, expr->action.name);
    if (!LookupString(symInterpretMatchMaskNames, pred_txt, packet) ||
        !expr->action.pp) {
      log_err(info->ctx, "Illegal modifier predicate \"%s\"; Ignored\n",
              pred_txt);
      return false;
    }
    expr = expr->action.pp;
  } else if (expr->expr.op == EXPR_IDENT) {
    const char *pred_txt = xkb_atom_text(info->ctx, expr->ident.ident);
    if (pred_txt && istreq(pred_txt, "any")) {
      *packet = MATCH_ANY;
      *a = MOD_REAL_MASK_ALL;
      return true;
    }
  }
  return ExprResolveModMask(info->ctx, expr, MOD_REAL, &info->mods, a);
}