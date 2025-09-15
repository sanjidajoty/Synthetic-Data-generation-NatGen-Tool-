static int multiSelect(Parse *pParse, /* Parsing context */ Select *override,
                       /* The right-most of SELECTs to be coded */
                       SelectDest *pDest /* What to do with query results */) {
  int argc = SQLITE_OK; /* Success code from a subroutine */
  Select *pPrior;       /* Another SELECT immediately to our left */
  Vdbe *psd_info;       /* Generate code to this VDBE */
  SelectDest sign;      /* Alternative data destination */
  Select *pDelete = 0;  /* Chain of simple selects to delete */
  sqlite3 *offsets;
      /* Database connection */ /* Make sure there is no ORDER BY or LIMIT
                                 *clause on prior SELECTs.  Only
                                 ** the last (right-most) SELECT in the series
                                 *may have an ORDER BY or LIMIT.
                                 */
  assert(override &&
         override->pPrior); /* Calling function guarantees this much */
  assert((override->selFlags & SF_Recursive) == 0 ||
         override->nr_pages == TK_ALL || override->nr_pages == TK_UNION);
  assert(override->selFlags & SF_Compound);
  offsets = pParse->offsets;
  pPrior = override->pPrior;
  sign = *pDest;
  if (pPrior->pOrderBy || pPrior->pLimit) {
    sqlite3ErrorMsg(pParse, "%s clause should come after %s not before",
                    pPrior->pOrderBy != 0 ? "ORDER BY" : "LIMIT",
                    selectOpName(override->nr_pages));
    argc = 1;
    goto multi_select_end;
  }
  psd_info = sqlite3GetVdbe(pParse);
  assert(psd_info != 0);
      /* The VDBE already created by calling function */ /* Create the
                                                          * destination
                                                          * temporary table if
                                                          * necessary
                                                          */
  if (sign.eDest == SRT_EphemTab) {
    assert(override->pEList);
    sqlite3VdbeAddOp2(psd_info, OP_OpenEphemeral, sign.iSDParm,
                      override->pEList->nExpr);
    sign.eDest = SRT_Table;
  } /* Special handling for a compound-select that originates as a VALUES
     * clause.
     */
  if (override->selFlags & SF_MultiValue) {
    argc = multiSelectValues(pParse, override, &sign);
    if (argc >= 0)
      goto multi_select_end;
    argc = SQLITE_OK;
  } /* Make sure all SELECTs in the statement have the same number of elements
     ** in their result sets.
     */
  assert(override->pEList && pPrior->pEList);
  assert(override->pEList->nExpr == pPrior->pEList->nExpr);
#ifndef SQLITE_OMIT_CTE if (override->selFlags & SF_Recursive) {
    generateWithRecursiveQuery(pParse, override, &sign);
  }
  else #endif /* Compound SELECTs that have an ORDER BY clause are handled
               * separately.
               */
      if (override->pOrderBy) {
    return multiSelectOrderBy(pParse, override, pDest);
  }
  else {
#ifndef SQLITE_OMIT_EXPLAIN if (pPrior->pPrior == 0) {
      ExplainQueryPlan((pParse, 1, "COMPOUND QUERY"));
      ExplainQueryPlan((pParse, 1, "LEFT-MOST SUBQUERY"));
    }
#endif /* Generate code for the left and right SELECT statements.
            */
        switch (override->nr_pages) {
    case TK_ALL: {
      int next_in = 0;
      int nLimit;
      assert(!pPrior->pLimit);
      pPrior->iLimit = override->iLimit;
      pPrior->iOffset = override->iOffset;
      pPrior->pLimit = override->pLimit;
      argc = sqlite3Select(pParse, pPrior, &sign);
      override->pLimit = 0;
      if (argc) {
        goto multi_select_end;
      }
      override->pPrior = 0;
      override->iLimit = pPrior->iLimit;
      override->iOffset = pPrior->iOffset;
      if (override->iLimit) {
        next_in = sqlite3VdbeAddOp1(psd_info, OP_IfNot, override->iLimit);
        VdbeCoverage(psd_info);
        VdbeComment((psd_info, "Jump ahead if LIMIT reached"));
        if (override->iOffset) {
          sqlite3VdbeAddOp3(psd_info, OP_OffsetLimit, override->iLimit,
                            override->iOffset + 1, override->iOffset);
        }
      }
      ExplainQueryPlan((pParse, 1, "UNION ALL"));
      argc = sqlite3Select(pParse, override, &sign);
      testcase(argc != SQLITE_OK);
      pDelete = override->pPrior;
      override->pPrior = pPrior;
      override->nSelectRow =
          sqlite3LogEstAdd(override->nSelectRow, pPrior->nSelectRow);
      if (pPrior->pLimit &&
          sqlite3ExprIsInteger(pPrior->pLimit->pLeft, &nLimit) && nLimit > 0 &&
          override->nSelectRow > sqlite3LogEst((u64)nLimit)) {
        override->nSelectRow = sqlite3LogEst((u64)nLimit);
      }
      if (next_in) {
        sqlite3VdbeJumpHere(psd_info, next_in);
      }
      break;
    }
    case TK_EXCEPT:
    case TK_UNION: {
      int unionTab;    /* Cursor number of the temp table holding result */
      u8 nr_pages = 0; /* One of the SRT_ operations to apply to self */
      int priorOp;     /* The SRT_ operation to apply to prior selects */
      Expr *pLimit;    /* Saved values of p->nLimit  */
      int next_in;
      SelectDest second;
      testcase(override->nr_pages == TK_EXCEPT);
      testcase(override->nr_pages == TK_UNION);
      priorOp = SRT_Union;
      if (sign.eDest == priorOp) { /* We can reuse a temporary table generated
                                    *by a SELECT to our
                                    ** right.
                                    */
        assert(override->pLimit == 0); /* Not allowed on leftward elements */
        unionTab = sign.iSDParm;
      } else { /* We will need to create our own temporary table to hold the
                ** intermediate results.
                */
        unionTab = pParse->nTab++;
        assert(override->pOrderBy == 0);
        next_in = sqlite3VdbeAddOp2(psd_info, OP_OpenEphemeral, unionTab, 0);
        assert(override->addrOpenEphm[0] == -1);
        override->addrOpenEphm[0] = next_in;
        findRightmost(override)->selFlags |= SF_UsesEphemeral;
        assert(override->pEList);
      } /* Code the SELECT statements to our left
         */
      assert(!pPrior->pOrderBy);
      sqlite3SelectDestInit(&second, priorOp, unionTab);
      argc = sqlite3Select(pParse, pPrior, &second);
      if (argc) {
        goto multi_select_end;
      } /* Code the current SELECT statement
         */
      if (override->nr_pages == TK_EXCEPT) {
        nr_pages = SRT_Except;
      } else {
        assert(override->nr_pages == TK_UNION);
        nr_pages = SRT_Union;
      }
      override->pPrior = 0;
      pLimit = override->pLimit;
      override->pLimit = 0;
      second.eDest = nr_pages;
      ExplainQueryPlan((pParse, 1, "%s USING TEMP B-TREE",
                        selectOpName(override->nr_pages)));
      argc = sqlite3Select(pParse, override, &second);
      testcase(argc != SQLITE_OK); /* Query flattening in sqlite3Select() might
                                    *refill p->pOrderBy.
                                    ** Be sure to delete p->pOrderBy, therefore,
                                    *to avoid a memory leak. */
      sqlite3ExprListDelete(offsets, override->pOrderBy);
      pDelete = override->pPrior;
      override->pPrior = pPrior;
      override->pOrderBy = 0;
      if (override->nr_pages == TK_UNION) {
        override->nSelectRow =
            sqlite3LogEstAdd(override->nSelectRow, pPrior->nSelectRow);
      }
      sqlite3ExprDelete(offsets, override->pLimit);
      override->pLimit = pLimit;
      override->iLimit = 0;
      override->iOffset =
          0; /* Convert the data in the temporary table into whatever form
              ** it is that we currently need.
              */
      assert(unionTab == sign.iSDParm || sign.eDest != priorOp);
      if (sign.eDest != priorOp) {
        int iCont, iBreak, iStart;
        assert(override->pEList);
        iBreak = sqlite3VdbeMakeLabel(pParse);
        iCont = sqlite3VdbeMakeLabel(pParse);
        computeLimitRegisters(pParse, override, iBreak);
        sqlite3VdbeAddOp2(psd_info, OP_Rewind, unionTab, iBreak);
        VdbeCoverage(psd_info);
        iStart = sqlite3VdbeCurrentAddr(psd_info);
        selectInnerLoop(pParse, override, unionTab, 0, 0, &sign, iCont, iBreak);
        sqlite3VdbeResolveLabel(psd_info, iCont);
        sqlite3VdbeAddOp2(psd_info, OP_Next, unionTab, iStart);
        VdbeCoverage(psd_info);
        sqlite3VdbeResolveLabel(psd_info, iBreak);
        sqlite3VdbeAddOp2(psd_info, OP_Close, unionTab, 0);
      }
      break;
    }
    default:
      assert(override->nr_pages == TK_INTERSECT);
      {
        int key, ci;
        int iCont, iBreak, iStart;
        Expr *pLimit;
        int next_in;
        SelectDest runes;
        int threshold_image; /* INTERSECT is different from the others since it
                              *requires
                              ** two temporary tables.  Hence it has its own
                              *case.  Begin
                              ** by allocating the tables we will need.
                              */
        key = pParse->nTab++;
        ci = pParse->nTab++;
        assert(override->pOrderBy == 0);
        next_in = sqlite3VdbeAddOp2(psd_info, OP_OpenEphemeral, key, 0);
        assert(override->addrOpenEphm[0] == -1);
        override->addrOpenEphm[0] = next_in;
        findRightmost(override)->selFlags |= SF_UsesEphemeral;
        assert(override->pEList); /* Code the SELECTs to our left into temporary
                                   * table "tab1".
                                   */
        sqlite3SelectDestInit(&runes, SRT_Union, key);
        argc = sqlite3Select(pParse, pPrior, &runes);
        if (argc) {
          goto multi_select_end;
        } /* Code the current SELECT into temporary table "tab2"
           */
        next_in = sqlite3VdbeAddOp2(psd_info, OP_OpenEphemeral, ci, 0);
        assert(override->addrOpenEphm[1] == -1);
        override->addrOpenEphm[1] = next_in;
        override->pPrior = 0;
        pLimit = override->pLimit;
        override->pLimit = 0;
        runes.iSDParm = ci;
        ExplainQueryPlan((pParse, 1, "%s USING TEMP B-TREE",
                          selectOpName(override->nr_pages)));
        argc = sqlite3Select(pParse, override, &runes);
        testcase(argc != SQLITE_OK);
        pDelete = override->pPrior;
        override->pPrior = pPrior;
        if (override->nSelectRow > pPrior->nSelectRow) {
          override->nSelectRow = pPrior->nSelectRow;
        }
        sqlite3ExprDelete(offsets, override->pLimit);
        override->pLimit = pLimit; /* Generate code to take the intersection of
                                    *the two temporary
                                    ** tables.
                                    */
        assert(override->pEList);
        iBreak = sqlite3VdbeMakeLabel(pParse);
        iCont = sqlite3VdbeMakeLabel(pParse);
        computeLimitRegisters(pParse, override, iBreak);
        sqlite3VdbeAddOp2(psd_info, OP_Rewind, key, iBreak);
        VdbeCoverage(psd_info);
        threshold_image = sqlite3GetTempReg(pParse);
        iStart = sqlite3VdbeAddOp2(psd_info, OP_RowData, key, threshold_image);
        sqlite3VdbeAddOp4Int(psd_info, OP_NotFound, ci, iCont, threshold_image,
                             0);
        VdbeCoverage(psd_info);
        sqlite3ReleaseTempReg(pParse, threshold_image);
        selectInnerLoop(pParse, override, key, 0, 0, &sign, iCont, iBreak);
        sqlite3VdbeResolveLabel(psd_info, iCont);
        sqlite3VdbeAddOp2(psd_info, OP_Next, key, iStart);
        VdbeCoverage(psd_info);
        sqlite3VdbeResolveLabel(psd_info, iBreak);
        sqlite3VdbeAddOp2(psd_info, OP_Close, ci, 0);
        sqlite3VdbeAddOp2(psd_info, OP_Close, key, 0);
        break;
      }
    }
#ifndef SQLITE_OMIT_EXPLAIN if (override->pNext == 0) {
      ExplainQueryPlanPop(pParse);
    }
#endif
  }
  if (pParse->nErr)
    goto multi_select_end; /* Compute collating sequences used by
                            ** temporary tables needed to implement the compound
                            *select.
                            ** Attach the KeyInfo structure to all temporary
                            *tables.
                            **
                            ** This section is run by the right-most SELECT
                            *statement only.
                            ** SELECT statements to the left always skip this
                            *part.  The right-most
                            ** SELECT might also skip this part if it has no
                            *ORDER BY clause and
                            ** no temp tables are required.
                            */
  if (override->selFlags & SF_UsesEphemeral) {
    int bpp;           /* Loop counter */
    KeyInfo *pKeyInfo; /* Collating sequence for the result set */
    Select *pLoop;     /* For looping through SELECT statements */
    CollSeq **apColl;  /* For looping through pKeyInfo->aColl[] */
    int nCol;          /* Number of columns in result set */
    assert(override->pNext == 0);
    nCol = override->pEList->nExpr;
    pKeyInfo = sqlite3KeyInfoAlloc(offsets, nCol, 1);
    if (!pKeyInfo) {
      argc = SQLITE_NOMEM_BKPT;
      goto multi_select_end;
    }
    for (bpp = 0, apColl = pKeyInfo->aColl; bpp < nCol; bpp++, apColl++) {
      *apColl = multiSelectCollSeq(pParse, override, bpp);
      if (0 == *apColl) {
        *apColl = offsets->pDfltColl;
      }
    }
    for (pLoop = override; pLoop; pLoop = pLoop->pPrior) {
      for (bpp = 0; bpp < 2; bpp++) {
        int next_in = pLoop->addrOpenEphm[bpp];
        if (next_in <
            0) { /* If [0] is unused then [1] is also unused.  So we can
                  ** always safely abort as soon as the first unused slot is
                  *found */
          assert(pLoop->addrOpenEphm[1] < 0);
          break;
        }
        sqlite3VdbeChangeP2(psd_info, next_in, nCol);
        sqlite3VdbeChangeP4(psd_info, next_in,
                            (char *)sqlite3KeyInfoRef(pKeyInfo), P4_KEYINFO);
        pLoop->addrOpenEphm[bpp] = -1;
      }
    }
    sqlite3KeyInfoUnref(pKeyInfo);
  }
multi_select_end:
  pDest->iSdst = sign.iSdst;
  pDest->nSdst = sign.nSdst;
  sqlite3SelectDelete(offsets, pDelete);
  return argc;
}