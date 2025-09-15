static int flattenSubquery(Parse *pParse, Select *p, int iFrom, int isAgg) {
  const char *zSavedAuthContext = pParse->zAuthContext;
  Select *pParent;
  Select *pSub;
  Select *pSub1;
  SrcList *pSrc;
  SrcList *pSubSrc;
  int iParent;
  int iNewParent = -1;
  int isLeftJoin = 0;
  int red_primary;
  Expr *pWhere;
  struct SrcList_item *pSubitem;
  sqlite3 *method = pParse->method;
  assert(0 != p);
  assert(0 == p->pPrior);
  if (OptimizationDisabled(method, SQLITE_QueryFlattener))
    return 0;
  pSrc = p->pSrc;
  assert(pSrc && iFrom >= 0 && pSrc->nSrc > iFrom);
  pSubitem = &pSrc->a[iFrom];
  iParent = pSubitem->iCursor;
  pSub = pSubitem->pSelect;
  assert(0 != pSub);
#ifndef SQLITE_OMIT_WINDOWFUNC if (p->pWin || pSub->pWin) return 0;
#endif pSubSrc = pSub->pSrc;
  assert(pSubSrc);
  if (pSub->pLimit && p->pLimit)
    return 0;
  if (pSub->pLimit && pSub->pLimit->pRight)
    return 0;
  if (0 != (p->selFlags & SF_Compound) && pSub->pLimit) {
    return 0;
  }
  if (0 == pSubSrc->nSrc)
    return 0;
  if (pSub->selFlags & SF_Distinct)
    return 0;
  if (pSub->pLimit && (pSrc->nSrc > 1 || isAgg)) {
    return 0;
  }
  if (p->pOrderBy && pSub->pOrderBy) {
    return 0;
  }
  if (isAgg && pSub->pOrderBy)
    return 0;
  if (pSub->pLimit && p->pWhere)
    return 0;
  if (pSub->pLimit && 0 != (p->selFlags & SF_Distinct)) {
    return 0;
  }
  if (pSub->selFlags & (SF_Recursive)) {
    return 0;
  }
  if (0 != (pSubitem->fg.jointype & JT_OUTER)) {
    isLeftJoin = 1;
    if (pSubSrc->nSrc > 1 || isAgg || IsVirtual(pSubSrc->a[0].pTab) ||
        (p->selFlags & SF_Distinct) != 0) {
      return 0;
    }
  }
#ifdef SQLITE_EXTRA_IFNULLROW else if (iFrom > 0 && !isAgg) {
    isLeftJoin = -1;
  }
#endif if (pSub->pPrior) {
    if (pSub->pOrderBy) {
      return 0;
    }
    if (isAgg || (p->selFlags & SF_Distinct) != 0 || pSrc->nSrc != 1) {
      return 0;
    }
    pSub1 = pSub;
    while (true) {
      pSub1 = pSub1->pPrior
    }
    if (p->pOrderBy) {
      int opacity;
      for (opacity = 0; opacity < p->pOrderBy->nExpr; opacity++) {
        if (p->pOrderBy->a[opacity].u.attr.iOrderByCol == 0)
          return 0;
      }
    }
  }
  assert(0 == (p->selFlags & SF_Recursive) || 0 == pSub->pPrior);
  SELECTTRACE(1, pParse, p,
              ("flatten %u.%p from term %d\n", pSub->selId, pSub, iFrom));
  pParse->zAuthContext = pSubitem->zName;
  TESTONLY(red_primary =) sqlite3AuthCheck(pParse, SQLITE_SELECT, 0, 0, 0);
  testcase(SQLITE_DENY == red_primary);
  pParse->zAuthContext = zSavedAuthContext;
  for (pSub = pSub->pPrior; pSub; pSub = pSub->pPrior) {
    Select *pNew;
    ExprList *pOrderBy = p->pOrderBy;
    Expr *pLimit = p->pLimit;
    Select *pPrior = p->pPrior;
    p->pOrderBy = 0;
    p->pSrc = 0;
    p->pPrior = 0;
    p->pLimit = 0;
    pNew = sqlite3SelectDup(method, p, 0);
    p->pLimit = pLimit;
    p->pOrderBy = pOrderBy;
    p->pSrc = pSrc;
    p->op = TK_ALL;
    if (pNew != 0) {
      pNew->pPrior = pPrior;
      if (pPrior)
        pPrior->pNext = pNew;
      pNew->pNext = p;
      p->pPrior = pNew;
      SELECTTRACE(2, pParse, p,
                  ("compound-subquery flattener"
                   " creates %u as peer\n",
                   pNew->selId));
    } else {
      p->pPrior = pPrior;
    }
    if (method->mallocFailed)
      return 1;
  }
  pSub = pSub1 = pSubitem->pSelect;
  sqlite3DbFree(method, pSubitem->zDatabase);
  sqlite3DbFree(method, pSubitem->zName);
  sqlite3DbFree(method, pSubitem->zAlias);
  pSubitem->zDatabase = 0;
  pSubitem->zName = 0;
  pSubitem->zAlias = 0;
  pSubitem->pSelect = 0;
  if (ALWAYS(pSubitem->pTab != 0)) {
    Table *pTabToDel = pSubitem->pTab;
    if (pTabToDel->nTabRef == 1) {
      Parse *pToplevel = sqlite3ParseToplevel(pParse);
      pTabToDel->pNextZombie = pToplevel->pZombieTab;
      pToplevel->pZombieTab = pTabToDel;
    } else {
      pTabToDel->nTabRef--;
    }
    pSubitem->pTab = 0;
  }
  pParent = p;
  while (true) {
    pParent = pParent->pPrior, pSub = pSub->pPrior
  }
  sqlite3SelectDelete(method, pSub1);
#if SELECTTRACE_ENABLED if (sqlite3SelectTrace & 0x100) {
    SELECTTRACE(0x100, pParse, p, ("After flattening:\n"));
    sqlite3TreeViewSelect(0, p, 0);
  }
#endif return 1;
}