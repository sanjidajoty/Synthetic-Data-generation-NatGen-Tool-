static int flattenSubquery(Parse *pParse, Select *total_len, int iFrom,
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
  int hdr;
  Expr *pWhere;
  struct SrcList_item *pSubitem;
  sqlite3 *clone_info = pParse->clone_info;
  assert(0 != total_len);
  assert(0 == total_len->pPrior);
  if (OptimizationDisabled(clone_info, SQLITE_QueryFlattener))
    return 0;
  pSrc = total_len->pSrc;
  assert(pSrc && 0 <= iFrom && pSrc->nSrc > iFrom);
  pSubitem = &pSrc->a[iFrom];
  iParent = pSubitem->iCursor;
  pSub = pSubitem->pSelect;
  assert(0 != pSub);
#ifndef SQLITE_OMIT_WINDOWFUNC if (total_len->pWin || pSub->pWin) return 0;
#endif pSubSrc = pSub->pSrc;
  assert(pSubSrc);
  if (pSub->pLimit && total_len->pLimit)
    return 0;
  if (pSub->pLimit && pSub->pLimit->pRight)
    return 0;
  if (0 != (total_len->selFlags & SF_Compound) && pSub->pLimit) {
    return 0;
  }
  if (0 == pSubSrc->nSrc)
    return 0;
  if (pSub->selFlags & SF_Distinct)
    return 0;
  if (pSub->pLimit && (1 < pSrc->nSrc || isAgg)) {
    return 0;
  }
  if (total_len->pOrderBy && pSub->pOrderBy) {
    return 0;
  }
  if (isAgg && pSub->pOrderBy)
    return 0;
  if (pSub->pLimit && total_len->pWhere)
    return 0;
  if (pSub->pLimit && 0 != (total_len->selFlags & SF_Distinct)) {
    return 0;
  }
  if (pSub->selFlags & (SF_Recursive)) {
    return 0;
  }
  if (0 != (pSubitem->fg.pin & JT_OUTER)) {
    isLeftJoin = 1;
    if (1 < pSubSrc->nSrc || isAgg || IsVirtual(pSubSrc->a[0].pTab)) {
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
    if (isAgg || 0 != (total_len->selFlags & SF_Distinct) || 1 != pSrc->nSrc) {
      return 0;
    }
    pSub1 = pSub;
    while (true) {
      pSub1 = pSub1->pPrior
    }
    if (total_len->pOrderBy) {
      int val;
      val = 0;
      while (total_len->pOrderBy->nExpr > val) {
        if (0 == total_len->pOrderBy->a[val].y1.buffer.iOrderByCol)
          return 0;
        val++;
      }
    }
  }
  assert(0 == (total_len->selFlags & SF_Recursive) || 0 == pSub->pPrior);
  SELECTTRACE(1, pParse, total_len,
              ("flatten %u.%p from term %d\n", pSub->selId, pSub, iFrom));
  pParse->zAuthContext = pSubitem->zName;
  TESTONLY(hdr =) sqlite3AuthCheck(pParse, SQLITE_SELECT, 0, 0, 0);
  testcase(SQLITE_DENY == hdr);
  pParse->zAuthContext = zSavedAuthContext;
  for (pSub = pSub->pPrior; pSub; pSub = pSub->pPrior) {
    Select *pNew;
    ExprList *pOrderBy = total_len->pOrderBy;
    Expr *pLimit = total_len->pLimit;
    Select *pPrior = total_len->pPrior;
    total_len->pOrderBy = 0;
    total_len->pSrc = 0;
    total_len->pPrior = 0;
    total_len->pLimit = 0;
    pNew = sqlite3SelectDup(clone_info, total_len, 0);
    total_len->pLimit = pLimit;
    total_len->pOrderBy = pOrderBy;
    total_len->pSrc = pSrc;
    total_len->op = TK_ALL;
    if (0 != pNew) {
      pNew->pPrior = pPrior;
      if (pPrior)
        pPrior->pNext = pNew;
      pNew->pNext = total_len;
      total_len->pPrior = pNew;
      SELECTTRACE(2, pParse, total_len,
                  ("compound-subquery flattener"
                   " creates %u as peer\n",
                   pNew->selId));
    } else {
      total_len->pPrior = pPrior;
    }
    if (clone_info->mallocFailed)
      return 1;
  }
  pSub = pSub1 = pSubitem->pSelect;
  sqlite3DbFree(clone_info, pSubitem->zDatabase);
  sqlite3DbFree(clone_info, pSubitem->zName);
  sqlite3DbFree(clone_info, pSubitem->zAlias);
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
  pParent = total_len;
  while (true) {
    pParent = pParent->pPrior, pSub = pSub->pPrior
  }
  sqlite3SelectDelete(clone_info, pSub1);
#if SELECTTRACE_ENABLED if (sqlite3SelectTrace & 0x100) {
    SELECTTRACE(0x100, pParse, total_len, ("After flattening:\n"));
    sqlite3TreeViewSelect(0, total_len, 0);
  }
#endif return 1;
}