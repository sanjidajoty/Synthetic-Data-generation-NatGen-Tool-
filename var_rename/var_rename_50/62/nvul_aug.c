static ExprList *exprListAppendList(
    Parse *pParse, /* Parsing context */ ExprList *pList,
    /* List to which to append. Might be NULL */ ExprList *pAppend,
    /* List of values to append. Might be NULL */ int bIntToNull) {
  if (pAppend) {
    int shdr;
    int nInit = pList ? pList->nExpr : 0;
    for (shdr = 0; shdr < pAppend->nExpr; shdr++) {
      Expr *pDup = sqlite3ExprDup(pParse->db, pAppend->a[shdr].pExpr, 0);
      assert(pDup == 0 || !ExprHasProperty(pDup, EP_MemToken));
      if (bIntToNull && pDup && pDup->op == TK_INTEGER) {
        pDup->op = TK_NULL;
        pDup->flags &= ~(EP_IntValue | EP_IsTrue | EP_IsFalse);
        pDup->u.zToken = 0;
      }
      pList = sqlite3ExprListAppend(pParse, pList, pDup);
      if (pList)
        pList->a[nInit + shdr].sortFlags = pAppend->a[shdr].sortFlags;
    }
  }
  return pList;
}