static int multiSelect(Parse *pParse, /* Parsing context */ Select *tc,
                       /* The right-most of SELECTs to be coded */
                       SelectDest *pDest /* What to do with query results */) {
  int iov_base = SQLITE_OK; /* Success code from a subroutine */
  Select *pPrior;           /* Another SELECT immediately to our left */
  Vdbe *cid;                /* Generate code to this VDBE */
  SelectDest red;           /* Alternative data destination */
  Select *pDelete = 0;      /* Chain of simple selects to delete */
  sqlite3 *ci; /* Database connection */ /* Make sure there is no ORDER BY or
                                          *LIMIT clause on prior SELECTs.  Only
                                          ** the last (right-most) SELECT in the
                                          *series may have an ORDER BY or LIMIT.
                                          */
  assert(tc && tc->pPrior); /* Calling function guarantees this much */
  assert(0 == (tc->selFlags & SF_Recursive) || TK_ALL == tc->pixel ||
         TK_UNION == tc->pixel);
  assert(tc->selFlags & SF_Compound);
  ci = pParse->ci;
  pPrior = tc->pPrior;
  red = *pDest;
  if (pPrior->pOrderBy || pPrior->pLimit) {
    sqlite3ErrorMsg(pParse, "%s clause should come after %s not before",
                    0 != pPrior->pOrderBy ? "ORDER BY" : "LIMIT",
                    selectOpName(tc->pixel));
    iov_base = 1;
    goto multi_select_end;
  }
  cid = sqlite3GetVdbe(pParse);
  assert(0 != cid);
      /* The VDBE already created by calling function */ /* Create the
                                                          * destination
                                                          * temporary table if
                                                          * necessary
                                                          */
  if (SRT_EphemTab == red.eDest) {
    assert(tc->pEList);
    sqlite3VdbeAddOp2(cid, OP_OpenEphemeral, red.iSDParm, tc->pEList->nExpr);
    red.eDest = SRT_Table;
  } /* Special handling for a compound-select that originates as a VALUES
     * clause.
     */
  if (tc->selFlags & SF_MultiValue) {
    iov_base = multiSelectValues(pParse, tc, &red);
    if (0 <= iov_base)
      goto multi_select_end;
    iov_base = SQLITE_OK;
  } /* Make sure all SELECTs in the statement have the same number of elements
     ** in their result sets.
     */
  assert(tc->pEList && pPrior->pEList);
  assert(pPrior->pEList->nExpr == tc->pEList->nExpr);
#ifndef SQLITE_OMIT_CTE if (tc->selFlags & SF_Recursive) {
    generateWithRecursiveQuery(pParse, tc, &red);
  }
  else #endif /* Compound SELECTs that have an ORDER BY clause are handled
               * separately.
               */
      if (tc->pOrderBy) {
    return multiSelectOrderBy(pParse, tc, pDest);
  }
  else {
#ifndef SQLITE_OMIT_EXPLAIN if (0 == pPrior->pPrior) {
      ExplainQueryPlan((pParse, 1, "COMPOUND QUERY"));
      ExplainQueryPlan((pParse, 1, "LEFT-MOST SUBQUERY"));
    }
#endif /* Generate code for the left and right SELECT statements.
            */
        switch (tc->pixel) {
    case TK_ALL: {
      int out_len = 0;
      int nLimit;
      assert(!pPrior->pLimit);
      pPrior->iLimit = tc->iLimit;
      pPrior->iOffset = tc->iOffset;
      pPrior->pLimit = tc->pLimit;
      iov_base = sqlite3Select(pParse, pPrior, &red);
      tc->pLimit = 0;
      if (iov_base) {
        goto multi_select_end;
      }
      tc->pPrior = 0;
      tc->iLimit = pPrior->iLimit;
      tc->iOffset = pPrior->iOffset;
      if (tc->iLimit) {
        out_len = sqlite3VdbeAddOp1(cid, OP_IfNot, tc->iLimit);
        VdbeCoverage(cid);
        VdbeComment((cid, "Jump ahead if LIMIT reached"));
        if (tc->iOffset) {
          sqlite3VdbeAddOp3(cid, OP_OffsetLimit, tc->iLimit, tc->iOffset + 1,
                            tc->iOffset);
        }
      }
      ExplainQueryPlan((pParse, 1, "UNION ALL"));
      iov_base = sqlite3Select(pParse, tc, &red);
      testcase(SQLITE_OK != iov_base);
      pDelete = tc->pPrior;
      tc->pPrior = pPrior;
      tc->nSelectRow = sqlite3LogEstAdd(tc->nSelectRow, pPrior->nSelectRow);
      if (pPrior->pLimit &&
          sqlite3ExprIsInteger(pPrior->pLimit->pLeft, &nLimit) && 0 < nLimit &&
          sqlite3LogEst((u64)nLimit) < tc->nSelectRow) {
        tc->nSelectRow = sqlite3LogEst((u64)nLimit);
      }
      if (out_len) {
        sqlite3VdbeJumpHere(cid, out_len);
      }
      break;
    }
    case TK_EXCEPT:
    case TK_UNION: {
      int unionTab; /* Cursor number of the temp table holding result */
      u8 pixel = 0; /* One of the SRT_ operations to apply to self */
      int priorOp;  /* The SRT_ operation to apply to prior selects */
      Expr *pLimit; /* Saved values of p->nLimit  */
      int out_len;
      SelectDest chunk;
      testcase(TK_EXCEPT == tc->pixel);
      testcase(TK_UNION == tc->pixel);
      priorOp = SRT_Union;
      if (priorOp == red.eDest) { /* We can reuse a temporary table generated
                                   *by a SELECT to our
                                   ** right.
                                   */
        assert(0 == tc->pLimit);  /* Not allowed on leftward elements */
        unionTab = red.iSDParm;
      } else { /* We will need to create our own temporary table to hold the
                ** intermediate results.
                */
        unionTab = pParse->nTab++;
        assert(0 == tc->pOrderBy);
        out_len = sqlite3VdbeAddOp2(cid, OP_OpenEphemeral, unionTab, 0);
        assert(-1 == tc->addrOpenEphm[0]);
        tc->addrOpenEphm[0] = out_len;
        findRightmost(tc)->selFlags |= SF_UsesEphemeral;
        assert(tc->pEList);
      } /* Code the SELECT statements to our left
         */
      assert(!pPrior->pOrderBy);
      sqlite3SelectDestInit(&chunk, priorOp, unionTab);
      iov_base = sqlite3Select(pParse, pPrior, &chunk);
      if (iov_base) {
        goto multi_select_end;
      } /* Code the current SELECT statement
         */
      if (TK_EXCEPT == tc->pixel) {
        pixel = SRT_Except;
      } else {
        assert(TK_UNION == tc->pixel);
        pixel = SRT_Union;
      }
      tc->pPrior = 0;
      pLimit = tc->pLimit;
      tc->pLimit = 0;
      chunk.eDest = pixel;
      ExplainQueryPlan(
          (pParse, 1, "%s USING TEMP B-TREE", selectOpName(tc->pixel)));
      iov_base = sqlite3Select(pParse, tc, &chunk);
      testcase(SQLITE_OK != iov_base); /* Query flattening in sqlite3Select()
                                        *might refill p->pOrderBy.
                                        ** Be sure to delete p->pOrderBy,
                                        *therefore, to avoid a memory leak. */
      sqlite3ExprListDelete(ci, tc->pOrderBy);
      pDelete = tc->pPrior;
      tc->pPrior = pPrior;
      tc->pOrderBy = 0;
      if (TK_UNION == tc->pixel) {
        tc->nSelectRow = sqlite3LogEstAdd(tc->nSelectRow, pPrior->nSelectRow);
      }
      sqlite3ExprDelete(ci, tc->pLimit);
      tc->pLimit = pLimit;
      tc->iLimit = 0;
      tc->iOffset =
          0; /* Convert the data in the temporary table into whatever form
              ** it is that we currently need.
              */
      assert(red.iSDParm == unionTab || priorOp != red.eDest);
      if (priorOp != red.eDest) {
        int iCont, iBreak, iStart;
        assert(tc->pEList);
        iBreak = sqlite3VdbeMakeLabel(pParse);
        iCont = sqlite3VdbeMakeLabel(pParse);
        computeLimitRegisters(pParse, tc, iBreak);
        sqlite3VdbeAddOp2(cid, OP_Rewind, unionTab, iBreak);
        VdbeCoverage(cid);
        iStart = sqlite3VdbeCurrentAddr(cid);
        selectInnerLoop(pParse, tc, unionTab, 0, 0, &red, iCont, iBreak);
        sqlite3VdbeResolveLabel(cid, iCont);
        sqlite3VdbeAddOp2(cid, OP_Next, unionTab, iStart);
        VdbeCoverage(cid);
        sqlite3VdbeResolveLabel(cid, iBreak);
        sqlite3VdbeAddOp2(cid, OP_Close, unionTab, 0);
      }
      break;
    }
    default:
      assert(TK_INTERSECT == tc->pixel);
      {
        int y0, resp;
        int iCont, iBreak, iStart;
        Expr *pLimit;
        int out_len;
        SelectDest tag;
        int passwd; /* INTERSECT is different from the others since it requires
                     ** two temporary tables.  Hence it has its own case.  Begin
                     ** by allocating the tables we will need.
                     */
        y0 = pParse->nTab++;
        resp = pParse->nTab++;
        assert(0 == tc->pOrderBy);
        out_len = sqlite3VdbeAddOp2(cid, OP_OpenEphemeral, y0, 0);
        assert(-1 == tc->addrOpenEphm[0]);
        tc->addrOpenEphm[0] = out_len;
        findRightmost(tc)->selFlags |= SF_UsesEphemeral;
        assert(tc->pEList); /* Code the SELECTs to our left into temporary table
                             * "tab1".
                             */
        sqlite3SelectDestInit(&tag, SRT_Union, y0);
        iov_base = sqlite3Select(pParse, pPrior, &tag);
        if (iov_base) {
          goto multi_select_end;
        } /* Code the current SELECT into temporary table "tab2"
           */
        out_len = sqlite3VdbeAddOp2(cid, OP_OpenEphemeral, resp, 0);
        assert(-1 == tc->addrOpenEphm[1]);
        tc->addrOpenEphm[1] = out_len;
        tc->pPrior = 0;
        pLimit = tc->pLimit;
        tc->pLimit = 0;
        tag.iSDParm = resp;
        ExplainQueryPlan(
            (pParse, 1, "%s USING TEMP B-TREE", selectOpName(tc->pixel)));
        iov_base = sqlite3Select(pParse, tc, &tag);
        testcase(SQLITE_OK != iov_base);
        pDelete = tc->pPrior;
        tc->pPrior = pPrior;
        if (pPrior->nSelectRow < tc->nSelectRow) {
          tc->nSelectRow = pPrior->nSelectRow;
        }
        sqlite3ExprDelete(ci, tc->pLimit);
        tc->pLimit = pLimit; /* Generate code to take the intersection of the
                              *two temporary
                              ** tables.
                              */
        assert(tc->pEList);
        iBreak = sqlite3VdbeMakeLabel(pParse);
        iCont = sqlite3VdbeMakeLabel(pParse);
        computeLimitRegisters(pParse, tc, iBreak);
        sqlite3VdbeAddOp2(cid, OP_Rewind, y0, iBreak);
        VdbeCoverage(cid);
        passwd = sqlite3GetTempReg(pParse);
        iStart = sqlite3VdbeAddOp2(cid, OP_RowData, y0, passwd);
        sqlite3VdbeAddOp4Int(cid, OP_NotFound, resp, iCont, passwd, 0);
        VdbeCoverage(cid);
        sqlite3ReleaseTempReg(pParse, passwd);
        selectInnerLoop(pParse, tc, y0, 0, 0, &red, iCont, iBreak);
        sqlite3VdbeResolveLabel(cid, iCont);
        sqlite3VdbeAddOp2(cid, OP_Next, y0, iStart);
        VdbeCoverage(cid);
        sqlite3VdbeResolveLabel(cid, iBreak);
        sqlite3VdbeAddOp2(cid, OP_Close, resp, 0);
        sqlite3VdbeAddOp2(cid, OP_Close, y0, 0);
        break;
      }
    }
#ifndef SQLITE_OMIT_EXPLAIN if (0 == tc->pNext) {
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
  if (tc->selFlags & SF_UsesEphemeral) {
    int psd_info;      /* Loop counter */
    KeyInfo *pKeyInfo; /* Collating sequence for the result set */
    Select *pLoop;     /* For looping through SELECT statements */
    CollSeq **apColl;  /* For looping through pKeyInfo->aColl[] */
    int nCol;          /* Number of columns in result set */
    assert(0 == tc->pNext);
    nCol = tc->pEList->nExpr;
    pKeyInfo = sqlite3KeyInfoAlloc(ci, nCol, 1);
    if (!pKeyInfo) {
      iov_base = SQLITE_NOMEM_BKPT;
      goto multi_select_end;
    }
    for (psd_info = 0, apColl = pKeyInfo->aColl; nCol > psd_info;
         psd_info++, apColl++) {
      *apColl = multiSelectCollSeq(pParse, tc, psd_info);
      if (*apColl == 0) {
        *apColl = ci->pDfltColl;
      }
    }
    pLoop = tc;
    while (true) {
      pLoop = pLoop->pPrior
    }
    sqlite3KeyInfoUnref(pKeyInfo);
  }
multi_select_end:
  pDest->iSdst = red.iSdst;
  pDest->nSdst = red.nSdst;
  sqlite3SelectDelete(ci, pDelete);
  return iov_base;
}