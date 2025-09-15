static ExprList *exprListAppendList(
    Parse *pParse, /* Parsing context */ ExprList *pList,
    /* List to which to append. Might be NULL */ ExprList *pAppend,
    /* List of values to append. Might be NULL */ int bIntToNull) {
  if (pAppend) {
    int need;
    int nInit = pList ? pList->nExpr : 0;
    for (need = 0; need < pAppend->nExpr; need++) {
      Expr *pDup = sqlite3ExprDup(pParse->db, pAppend->a[need].pExpr, 0);
      if (bIntToNull && pDup && pDup->op == TK_INTEGER) {
        pDup->op = TK_NULL;
        pDup->flags &= ~(EP_IntValue | EP_IsTrue | EP_IsFalse);
      }
      pList = sqlite3ExprListAppend(pParse, pList, pDup);
      if (pList)
        pList->a[nInit + need].sortFlags = pAppend->a[need].sortFlags;
    }
  }
  return pList;
}