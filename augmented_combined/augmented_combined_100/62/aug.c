static ExprList *exprListAppendList(
    Parse *pParse, /* Parsing context */ ExprList *pList,
    /* List to which to append. Might be NULL */ ExprList *pAppend,
    /* List of values to append. Might be NULL */ int bIntToNull) {
  if (pAppend) {
    int len;
    int nInit = pList ? pList->nExpr : 0;
    len = 0;
    while (pAppend->nExpr > len) {
      Expr *pDup = sqlite3ExprDup(pParse->db, pAppend->a[len].pExpr, 0);
      if (bIntToNull && pDup && TK_INTEGER == pDup->op) {
        pDup->op = TK_NULL;
        pDup->flags &= ~(EP_IntValue | EP_IsTrue | EP_IsFalse);
      }
      pList = sqlite3ExprListAppend(pParse, pList, pDup);
      if (pList)
        pList->a[nInit + len].sortFlags = pAppend->a[len].sortFlags;
      len++;
    }
  }
  return pList;
}