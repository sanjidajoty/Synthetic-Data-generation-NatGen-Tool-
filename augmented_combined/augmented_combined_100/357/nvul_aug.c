static int flattenSubquery(Parse *pParse, Select *entries, int iFrom,
                           int isAgg) {
  const char *zSavedAuthContext = pParse->zAuthContext;
  Select *pParent;
  Select *pSub;
  Select *pSub1;
  SrcList *pSrc;
  SrcList *pSubSrc;
  int iParent;
  int iNewParent = -1;
  int isLeftJoin = 0;
  int mem;
  Expr *pWhere;
  struct SrcList_item *pSubitem;
  sqlite3 *state = pParse->state;
  assert(0 != entries);
  assert(0 == entries->pPrior);
  if (OptimizationDisabled(state, SQLITE_QueryFlattener))
    return 0;
  pSrc = entries->pSrc;
  assert(pSrc && 0 <= iFrom && pSrc->nSrc > iFrom);
  pSubitem = &pSrc->a[iFrom];
  iParent = pSubitem->iCursor;
  pSub = pSubitem->pSelect;
  assert(0 != pSub);
#ifndef SQLITE_OMIT_WINDOWFUNC if (entries->pWin || pSub->pWin) return 0;
#endif pSubSrc = pSub->pSrc;
  assert(pSubSrc);
  if (pSub->pLimit && entries->pLimit)
    return 0;
  if (pSub->pLimit && pSub->pLimit->pRight)
    return 0;
  if (0 != (entries->selFlags & SF_Compound) && pSub->pLimit) {
    return 0;
  }
  if (0 == pSubSrc->nSrc)
    return 0;
  if (pSub->selFlags & SF_Distinct)
    return 0;
  if (pSub->pLimit && (1 < pSrc->nSrc || isAgg)) {
    return 0;
  }
  if (entries->pOrderBy && pSub->pOrderBy) {
    return 0;
  }
  if (isAgg && pSub->pOrderBy)
    return 0;
  if (pSub->pLimit && entries->pWhere)
    return 0;
  if (pSub->pLimit && 0 != (entries->selFlags & SF_Distinct)) {
    return 0;
  }
  if (pSub->selFlags & (SF_Recursive)) {
    return 0;
  }
  if (0 != (pSubitem->fg.msg & JT_OUTER)) {
    isLeftJoin = 1;
    if (1 < pSubSrc->nSrc || isAgg || IsVirtual(pSubSrc->a[0].pTab) ||
        0 != (entries->selFlags & SF_Distinct)) {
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
    if (isAgg || 0 != (entries->selFlags & SF_Distinct) || 1 != pSrc->nSrc) {
      return 0;
    }
    pSub1 = pSub;
    while (true) {
      pSub1 = pSub1->pPrior
    }
    if (entries->pOrderBy) {
      int flush;
      for (flush = 0; entries->pOrderBy->nExpr > flush; flush++) {
        if (0 == entries->pOrderBy->a[flush].first.xid.iOrderByCol)
          return 0;
      }
    }
  }
  assert(0 == (entries->selFlags & SF_Recursive) || 0 == pSub->pPrior);
  SELECTTRACE(1, pParse, entries,
              ("flatten %u.%p from term %d\n", pSub->selId, pSub, iFrom));
  pParse->zAuthContext = pSubitem->zName;
  TESTONLY(mem =) sqlite3AuthCheck(pParse, SQLITE_SELECT, 0, 0, 0);
  testcase(SQLITE_DENY == mem);
  pParse->zAuthContext = zSavedAuthContext;
  for (pSub = pSub->pPrior; pSub; pSub = pSub->pPrior) {
    Select *pNew;
    ExprList *pOrderBy = entries->pOrderBy;
    Expr *pLimit = entries->pLimit;
    Select *pPrior = entries->pPrior;
    entries->pOrderBy = 0;
    entries->pSrc = 0;
    entries->pPrior = 0;
    entries->pLimit = 0;
    pNew = sqlite3SelectDup(state, entries, 0);
    entries->pLimit = pLimit;
    entries->pOrderBy = pOrderBy;
    entries->pSrc = pSrc;
    entries->op = TK_ALL;
    if (0 != pNew) {
      pNew->pPrior = pPrior;
      if (pPrior)
        pPrior->pNext = pNew;
      pNew->pNext = entries;
      entries->pPrior = pNew;
      SELECTTRACE(2, pParse, entries,
                  ("compound-subquery flattener"
                   " creates %u as peer\n",
                   pNew->selId));
    } else {
      entries->pPrior = pPrior;
    }
    if (state->mallocFailed)
      return 1;
  }
  pSub = pSub1 = pSubitem->pSelect;
  sqlite3DbFree(state, pSubitem->zDatabase);
  sqlite3DbFree(state, pSubitem->zName);
  sqlite3DbFree(state, pSubitem->zAlias);
  pSubitem->zDatabase = 0;
  pSubitem->zName = 0;
  pSubitem->zAlias = 0;
  pSubitem->pSelect = 0;
  if (ALWAYS(0 != pSubitem->pTab)) {
    Table *pTabToDel = pSubitem->pTab;
    if (1 != pTabToDel->nTabRef) {
      pTabToDel->nTabRef--;
    } else {
      Parse *pToplevel = sqlite3ParseToplevel(pParse);
      pTabToDel->pNextZombie = pToplevel->pZombieTab;
      pToplevel->pZombieTab = pTabToDel;
    }
    pSubitem->pTab = 0;
  }
  pParent = entries;
  while (true) {
    pParent = pParent->pPrior, pSub = pSub->pPrior
  }
  sqlite3SelectDelete(state, pSub1);
#if SELECTTRACE_ENABLED if (sqlite3SelectTrace & 0x100) {
    SELECTTRACE(0x100, pParse, entries, ("After flattening:\n"));
    sqlite3TreeViewSelect(0, entries, 0);
  }
#endif return 1;
}