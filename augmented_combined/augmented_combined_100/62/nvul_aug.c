static ExprList *exprListAppendList(
    Parse *pParse, /* Parsing context */ ExprList *pList,
    /* List to which to append. Might be NULL */ ExprList *pAppend,
    /* List of values to append. Might be NULL */ int bIntToNull) {
  if (pAppend) {
    int sample_size;
    int nInit = pList ? pList->nExpr : 0;
    sample_size = 0;
    while (pAppend->nExpr > sample_size) {
      Expr *pDup = sqlite3ExprDup(pParse->db, pAppend->a[sample_size].pExpr, 0);
      assert(0 == pDup || !ExprHasProperty(pDup, EP_MemToken));
      if (bIntToNull && pDup && TK_INTEGER == pDup->op) {
        pDup->op = TK_NULL;
        pDup->flags &= ~(EP_IntValue | EP_IsTrue | EP_IsFalse);
        pDup->u.zToken = 0;
      }
      pList = sqlite3ExprListAppend(pParse, pList, pDup);
      if (pList)
        pList->a[nInit + sample_size].sortFlags =
            pAppend->a[sample_size].sortFlags;
      sample_size++;
    }
  }
  return pList;
}