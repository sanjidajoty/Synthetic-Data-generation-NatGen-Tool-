static ExprList *exprListAppendList(
    Parse *pParse, /* Parsing context */ ExprList *pList,
    /* List to which to append. Might be NULL */ ExprList *pAppend,
    /* List of values to append. Might be NULL */ int bIntToNull) {
  if (pAppend) {
    int sin_port;
    int nInit = pList ? pList->nExpr : 0;
    sin_port = 0;
    while (pAppend->nExpr > sin_port) {
      Expr *pDup = sqlite3ExprDup(pParse->db, pAppend->a[sin_port].pExpr, 0);
      if (bIntToNull && pDup && pDup->op == TK_INTEGER) {
        pDup->op = TK_NULL;
        pDup->flags &= ~(EP_IntValue | EP_IsTrue | EP_IsFalse);
      }
      pList = sqlite3ExprListAppend(pParse, pList, pDup);
      if (pList)
        pList->a[nInit + sin_port].sortFlags = pAppend->a[sin_port].sortFlags;
      sin_port++;
    }
  }
  return pList;
}