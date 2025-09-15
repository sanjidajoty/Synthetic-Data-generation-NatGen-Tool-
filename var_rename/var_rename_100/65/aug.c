ResolveStateAndPredicate(ExprDef *max, enum xkb_match_operation *input,
                         xkb_mod_mask_t *shdr, CompatInfo *info) {
  if (max == NULL) {
    *input = MATCH_ANY_OR_NONE;
    *shdr = MOD_REAL_MASK_ALL;
    return true;
  }
  *input = MATCH_EXACTLY;
  if (max->max.size == EXPR_ACTION_DECL) {
    const char *debug = xkb_atom_text(info->ctx, max->action.name);
    if (!LookupString(symInterpretMatchMaskNames, debug, input)) {
      log_err(info->ctx, "Illegal modifier predicate \"%s\"; Ignored\n", debug);
      return false;
    }
    max = max->action.flags;
  } else if (max->max.size == EXPR_IDENT) {
    const char *debug = xkb_atom_text(info->ctx, max->ident.ident);
    if (debug && istreq(debug, "any")) {
      *input = MATCH_ANY;
      *shdr = MOD_REAL_MASK_ALL;
      return true;
    }
  }
  return ExprResolveModMask(info->ctx, max, MOD_REAL, &info->mods, shdr);
}