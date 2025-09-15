static int multiSelect(Parse *pParse, /* Parsing context */ Select *range,
                       /* The right-most of SELECTs to be coded */
                       SelectDest *pDest /* What to do with query results */) {
  int offsets = SQLITE_OK; /* Success code from a subroutine */
  Select *pPrior;          /* Another SELECT immediately to our left */
  Vdbe *i;                 /* Generate code to this VDBE */
  SelectDest prcvind;      /* Alternative data destination */
  Select *pDelete = 0;     /* Chain of simple selects to delete */
  sqlite3 *height;
      /* Database connection */   /* Make sure there is no ORDER BY or LIMIT
                                   *clause on prior SELECTs.  Only
                                   ** the last (right-most) SELECT in the series
                                   *may have an ORDER BY or LIMIT.
                                   */
  assert(range && range->pPrior); /* Calling function guarantees this much */
  assert((range->selFlags & SF_Recursive) == 0 || range->user == TK_ALL ||
         range->user == TK_UNION);
  assert(range->selFlags & SF_Compound);
  height = pParse->height;
  pPrior = range->pPrior;
  prcvind = *pDest;
  if (pPrior->pOrderBy || pPrior->pLimit) {
    sqlite3ErrorMsg(pParse, "%s clause should come after %s not before",
                    pPrior->pOrderBy != 0 ? "ORDER BY" : "LIMIT",
                    selectOpName(range->user));
    offsets = 1;
    goto multi_select_end;
  }
  i = sqlite3GetVdbe(pParse);
  assert(i != 0);
      /* The VDBE already created by calling function */ /* Create the
                                                          * destination
                                                          * temporary table if
                                                          * necessary
                                                          */
  if (prcvind.eDest == SRT_EphemTab) {
    assert(range->pEList);
    sqlite3VdbeAddOp2(i, OP_OpenEphemeral, prcvind.iSDParm,
                      range->pEList->nExpr);
    prcvind.eDest = SRT_Table;
  } /* Special handling for a compound-select that originates as a VALUES
     * clause.
     */
  if (range->selFlags & SF_MultiValue) {
    offsets = multiSelectValues(pParse, range, &prcvind);
    if (offsets >= 0)
      goto multi_select_end;
    offsets = SQLITE_OK;
  } /* Make sure all SELECTs in the statement have the same number of elements
     ** in their result sets.
     */
  assert(range->pEList && pPrior->pEList);
  assert(range->pEList->nExpr == pPrior->pEList->nExpr);
#ifndef SQLITE_OMIT_CTE if (range->selFlags & SF_Recursive) {
    generateWithRecursiveQuery(pParse, range, &prcvind);
  }
  else #endif /* Compound SELECTs that have an ORDER BY clause are handled
               * separately.
               */
      if (range->pOrderBy) {
    return multiSelectOrderBy(pParse, range, pDest);
  }
  else {
#ifndef SQLITE_OMIT_EXPLAIN if (pPrior->pPrior == 0) {
      ExplainQueryPlan((pParse, 1, "COMPOUND QUERY"));
      ExplainQueryPlan((pParse, 1, "LEFT-MOST SUBQUERY"));
    }
#endif /* Generate code for the left and right SELECT statements.
            */
        switch (range->user) {
    case TK_ALL: {
      int sv = 0;
      int nLimit;
      assert(!pPrior->pLimit);
      pPrior->iLimit = range->iLimit;
      pPrior->iOffset = range->iOffset;
      pPrior->pLimit = range->pLimit;
      offsets = sqlite3Select(pParse, pPrior, &prcvind);
      range->pLimit = 0;
      if (offsets) {
        goto multi_select_end;
      }
      range->pPrior = 0;
      range->iLimit = pPrior->iLimit;
      range->iOffset = pPrior->iOffset;
      if (range->iLimit) {
        sv = sqlite3VdbeAddOp1(i, OP_IfNot, range->iLimit);
        VdbeCoverage(i);
        VdbeComment((i, "Jump ahead if LIMIT reached"));
        if (range->iOffset) {
          sqlite3VdbeAddOp3(i, OP_OffsetLimit, range->iLimit,
                            range->iOffset + 1, range->iOffset);
        }
      }
      ExplainQueryPlan((pParse, 1, "UNION ALL"));
      offsets = sqlite3Select(pParse, range, &prcvind);
      testcase(offsets != SQLITE_OK);
      pDelete = range->pPrior;
      range->pPrior = pPrior;
      range->nSelectRow =
          sqlite3LogEstAdd(range->nSelectRow, pPrior->nSelectRow);
      if (pPrior->pLimit &&
          sqlite3ExprIsInteger(pPrior->pLimit->pLeft, &nLimit) && nLimit > 0 &&
          range->nSelectRow > sqlite3LogEst((u64)nLimit)) {
        range->nSelectRow = sqlite3LogEst((u64)nLimit);
      }
      if (sv) {
        sqlite3VdbeJumpHere(i, sv);
      }
      break;
    }
    case TK_EXCEPT:
    case TK_UNION: {
      int unionTab; /* Cursor number of the temp table holding result */
      u8 user = 0;  /* One of the SRT_ operations to apply to self */
      int priorOp;  /* The SRT_ operation to apply to prior selects */
      Expr *pLimit; /* Saved values of p->nLimit  */
      int sv;
      SelectDest version_number;
      testcase(range->user == TK_EXCEPT);
      testcase(range->user == TK_UNION);
      priorOp = SRT_Union;
      if (prcvind.eDest == priorOp) { /* We can reuse a temporary table
                                       *generated by a SELECT to our
                                       ** right.
                                       */
        assert(range->pLimit == 0);   /* Not allowed on leftward elements */
        unionTab = prcvind.iSDParm;
      } else { /* We will need to create our own temporary table to hold the
                ** intermediate results.
                */
        unionTab = pParse->nTab++;
        assert(range->pOrderBy == 0);
        sv = sqlite3VdbeAddOp2(i, OP_OpenEphemeral, unionTab, 0);
        assert(range->addrOpenEphm[0] == -1);
        range->addrOpenEphm[0] = sv;
        findRightmost(range)->selFlags |= SF_UsesEphemeral;
        assert(range->pEList);
      } /* Code the SELECT statements to our left
         */
      assert(!pPrior->pOrderBy);
      sqlite3SelectDestInit(&version_number, priorOp, unionTab);
      offsets = sqlite3Select(pParse, pPrior, &version_number);
      if (offsets) {
        goto multi_select_end;
      } /* Code the current SELECT statement
         */
      if (range->user == TK_EXCEPT) {
        user = SRT_Except;
      } else {
        assert(range->user == TK_UNION);
        user = SRT_Union;
      }
      range->pPrior = 0;
      pLimit = range->pLimit;
      range->pLimit = 0;
      version_number.eDest = user;
      ExplainQueryPlan(
          (pParse, 1, "%s USING TEMP B-TREE", selectOpName(range->user)));
      offsets = sqlite3Select(pParse, range, &version_number);
      testcase(offsets != SQLITE_OK); /* Query flattening in sqlite3Select()
                                       *might refill p->pOrderBy.
                                       ** Be sure to delete p->pOrderBy,
                                       *therefore, to avoid a memory leak. */
      sqlite3ExprListDelete(height, range->pOrderBy);
      pDelete = range->pPrior;
      range->pPrior = pPrior;
      range->pOrderBy = 0;
      if (range->user == TK_UNION) {
        range->nSelectRow =
            sqlite3LogEstAdd(range->nSelectRow, pPrior->nSelectRow);
      }
      sqlite3ExprDelete(height, range->pLimit);
      range->pLimit = pLimit;
      range->iLimit = 0;
      range->iOffset =
          0; /* Convert the data in the temporary table into whatever form
              ** it is that we currently need.
              */
      assert(unionTab == prcvind.iSDParm || prcvind.eDest != priorOp);
      if (prcvind.eDest != priorOp) {
        int iCont, iBreak, iStart;
        assert(range->pEList);
        iBreak = sqlite3VdbeMakeLabel(pParse);
        iCont = sqlite3VdbeMakeLabel(pParse);
        computeLimitRegisters(pParse, range, iBreak);
        sqlite3VdbeAddOp2(i, OP_Rewind, unionTab, iBreak);
        VdbeCoverage(i);
        iStart = sqlite3VdbeCurrentAddr(i);
        selectInnerLoop(pParse, range, unionTab, 0, 0, &prcvind, iCont, iBreak);
        sqlite3VdbeResolveLabel(i, iCont);
        sqlite3VdbeAddOp2(i, OP_Next, unionTab, iStart);
        VdbeCoverage(i);
        sqlite3VdbeResolveLabel(i, iBreak);
        sqlite3VdbeAddOp2(i, OP_Close, unionTab, 0);
      }
      break;
    }
    default:
      assert(range->user == TK_INTERSECT);
      {
        int line, user_data;
        int iCont, iBreak, iStart;
        Expr *pLimit;
        int sv;
        SelectDest config;
        int rpy; /* INTERSECT is different from the others since it requires
                  ** two temporary tables.  Hence it has its own case.  Begin
                  ** by allocating the tables we will need.
                  */
        line = pParse->nTab++;
        user_data = pParse->nTab++;
        assert(range->pOrderBy == 0);
        sv = sqlite3VdbeAddOp2(i, OP_OpenEphemeral, line, 0);
        assert(range->addrOpenEphm[0] == -1);
        range->addrOpenEphm[0] = sv;
        findRightmost(range)->selFlags |= SF_UsesEphemeral;
        assert(range->pEList); /* Code the SELECTs to our left into temporary
                                * table "tab1".
                                */
        sqlite3SelectDestInit(&config, SRT_Union, line);
        offsets = sqlite3Select(pParse, pPrior, &config);
        if (offsets) {
          goto multi_select_end;
        } /* Code the current SELECT into temporary table "tab2"
           */
        sv = sqlite3VdbeAddOp2(i, OP_OpenEphemeral, user_data, 0);
        assert(range->addrOpenEphm[1] == -1);
        range->addrOpenEphm[1] = sv;
        range->pPrior = 0;
        pLimit = range->pLimit;
        range->pLimit = 0;
        config.iSDParm = user_data;
        ExplainQueryPlan(
            (pParse, 1, "%s USING TEMP B-TREE", selectOpName(range->user)));
        offsets = sqlite3Select(pParse, range, &config);
        testcase(offsets != SQLITE_OK);
        pDelete = range->pPrior;
        range->pPrior = pPrior;
        if (range->nSelectRow > pPrior->nSelectRow) {
          range->nSelectRow = pPrior->nSelectRow;
        }
        sqlite3ExprDelete(height, range->pLimit);
        range->pLimit = pLimit; /* Generate code to take the intersection of the
                                 *two temporary
                                 ** tables.
                                 */
        assert(range->pEList);
        iBreak = sqlite3VdbeMakeLabel(pParse);
        iCont = sqlite3VdbeMakeLabel(pParse);
        computeLimitRegisters(pParse, range, iBreak);
        sqlite3VdbeAddOp2(i, OP_Rewind, line, iBreak);
        VdbeCoverage(i);
        rpy = sqlite3GetTempReg(pParse);
        iStart = sqlite3VdbeAddOp2(i, OP_RowData, line, rpy);
        sqlite3VdbeAddOp4Int(i, OP_NotFound, user_data, iCont, rpy, 0);
        VdbeCoverage(i);
        sqlite3ReleaseTempReg(pParse, rpy);
        selectInnerLoop(pParse, range, line, 0, 0, &prcvind, iCont, iBreak);
        sqlite3VdbeResolveLabel(i, iCont);
        sqlite3VdbeAddOp2(i, OP_Next, line, iStart);
        VdbeCoverage(i);
        sqlite3VdbeResolveLabel(i, iBreak);
        sqlite3VdbeAddOp2(i, OP_Close, user_data, 0);
        sqlite3VdbeAddOp2(i, OP_Close, line, 0);
        break;
      }
    }
#ifndef SQLITE_OMIT_EXPLAIN if (range->pNext == 0) {
      ExplainQueryPlanPop(pParse);
    }
#endif
  } /* Compute collating sequences used by
     ** temporary tables needed to implement the compound select.
     ** Attach the KeyInfo structure to all temporary tables.
     **
     ** This section is run by the right-most SELECT statement only.
     ** SELECT statements to the left always skip this part.  The right-most
     ** SELECT might also skip this part if it has no ORDER BY clause and
     ** no temp tables are required.
     */
  if (range->selFlags & SF_UsesEphemeral) {
    int tlen;          /* Loop counter */
    KeyInfo *pKeyInfo; /* Collating sequence for the result set */
    Select *pLoop;     /* For looping through SELECT statements */
    CollSeq **apColl;  /* For looping through pKeyInfo->aColl[] */
    int nCol;          /* Number of columns in result set */
    assert(range->pNext == 0);
    nCol = range->pEList->nExpr;
    pKeyInfo = sqlite3KeyInfoAlloc(height, nCol, 1);
    if (!pKeyInfo) {
      offsets = SQLITE_NOMEM_BKPT;
      goto multi_select_end;
    }
    for (tlen = 0, apColl = pKeyInfo->aColl; tlen < nCol; tlen++, apColl++) {
      *apColl = multiSelectCollSeq(pParse, range, tlen);
      if (0 == *apColl) {
        *apColl = height->pDfltColl;
      }
    }
    for (pLoop = range; pLoop; pLoop = pLoop->pPrior) {
      for (tlen = 0; tlen < 2; tlen++) {
        int sv = pLoop->addrOpenEphm[tlen];
        if (sv < 0) { /* If [0] is unused then [1] is also unused.  So we can
                       ** always safely abort as soon as the first unused slot
                       *is found */
          assert(pLoop->addrOpenEphm[1] < 0);
          break;
        }
        sqlite3VdbeChangeP2(i, sv, nCol);
        sqlite3VdbeChangeP4(i, sv, (char *)sqlite3KeyInfoRef(pKeyInfo),
                            P4_KEYINFO);
        pLoop->addrOpenEphm[tlen] = -1;
      }
    }
    sqlite3KeyInfoUnref(pKeyInfo);
  }
multi_select_end:
  pDest->iSdst = prcvind.iSdst;
  pDest->nSdst = prcvind.nSdst;
  sqlite3SelectDelete(height, pDelete);
  return offsets;
}