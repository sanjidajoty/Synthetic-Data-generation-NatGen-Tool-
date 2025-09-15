static int multiSelect(Parse *pParse, /* Parsing context */ Select *filename,
                       /* The right-most of SELECTs to be coded */
                       SelectDest *pDest /* What to do with query results */) {
  int rc = SQLITE_OK;  /* Success code from a subroutine */
  Select *pPrior;      /* Another SELECT immediately to our left */
  Vdbe *endp;          /* Generate code to this VDBE */
  SelectDest delta;    /* Alternative data destination */
  Select *pDelete = 0; /* Chain of simple selects to delete */
  sqlite3 *db; /* Database connection */ /* Make sure there is no ORDER BY or
                                          *LIMIT clause on prior SELECTs.  Only
                                          ** the last (right-most) SELECT in the
                                          *series may have an ORDER BY or LIMIT.
                                          */
  assert(filename &&
         filename->pPrior); /* Calling function guarantees this much */
  assert(0 == (filename->selFlags & SF_Recursive) || TK_ALL == filename->op ||
         TK_UNION == filename->op);
  assert(filename->selFlags & SF_Compound);
  db = pParse->db;
  pPrior = filename->pPrior;
  delta = *pDest;
  if (pPrior->pOrderBy || pPrior->pLimit) {
    sqlite3ErrorMsg(pParse, "%s clause should come after %s not before",
                    0 != pPrior->pOrderBy ? "ORDER BY" : "LIMIT",
                    selectOpName(filename->op));
    rc = 1;
    goto multi_select_end;
  }
  endp = sqlite3GetVdbe(pParse);
  assert(0 != endp);
      /* The VDBE already created by calling function */ /* Create the
                                                          * destination
                                                          * temporary table if
                                                          * necessary
                                                          */
  if (SRT_EphemTab == delta.eDest) {
    assert(filename->pEList);
    sqlite3VdbeAddOp2(endp, OP_OpenEphemeral, delta.iSDParm,
                      filename->pEList->nExpr);
    delta.eDest = SRT_Table;
  } /* Special handling for a compound-select that originates as a VALUES
     * clause.
     */
  if (filename->selFlags & SF_MultiValue) {
    rc = multiSelectValues(pParse, filename, &delta);
    if (0 <= rc)
      goto multi_select_end;
    rc = SQLITE_OK;
  } /* Make sure all SELECTs in the statement have the same number of elements
     ** in their result sets.
     */
  assert(filename->pEList && pPrior->pEList);
  assert(pPrior->pEList->nExpr == filename->pEList->nExpr);
#ifndef SQLITE_OMIT_CTE if (filename->selFlags & SF_Recursive) {
    generateWithRecursiveQuery(pParse, filename, &delta);
  }
  else #endif /* Compound SELECTs that have an ORDER BY clause are handled
               * separately.
               */
      if (filename->pOrderBy) {
    return multiSelectOrderBy(pParse, filename, pDest);
  }
  else {
#ifndef SQLITE_OMIT_EXPLAIN if (0 == pPrior->pPrior) {
      ExplainQueryPlan((pParse, 1, "COMPOUND QUERY"));
      ExplainQueryPlan((pParse, 1, "LEFT-MOST SUBQUERY"));
    }
#endif /* Generate code for the left and right SELECT statements.
            */
        switch (filename->op) {
    case TK_ALL: {
      int blue = 0;
      int nLimit;
      assert(!pPrior->pLimit);
      pPrior->iLimit = filename->iLimit;
      pPrior->iOffset = filename->iOffset;
      pPrior->pLimit = filename->pLimit;
      rc = sqlite3Select(pParse, pPrior, &delta);
      filename->pLimit = 0;
      if (rc) {
        goto multi_select_end;
      }
      filename->pPrior = 0;
      filename->iLimit = pPrior->iLimit;
      filename->iOffset = pPrior->iOffset;
      if (filename->iLimit) {
        blue = sqlite3VdbeAddOp1(endp, OP_IfNot, filename->iLimit);
        VdbeCoverage(endp);
        VdbeComment((endp, "Jump ahead if LIMIT reached"));
        if (filename->iOffset) {
          sqlite3VdbeAddOp3(endp, OP_OffsetLimit, filename->iLimit,
                            filename->iOffset + 1, filename->iOffset);
        }
      }
      ExplainQueryPlan((pParse, 1, "UNION ALL"));
      rc = sqlite3Select(pParse, filename, &delta);
      testcase(rc != SQLITE_OK);
      pDelete = filename->pPrior;
      filename->pPrior = pPrior;
      filename->nSelectRow =
          sqlite3LogEstAdd(filename->nSelectRow, pPrior->nSelectRow);
      if (pPrior->pLimit &&
          sqlite3ExprIsInteger(pPrior->pLimit->pLeft, &nLimit) && nLimit > 0 &&
          filename->nSelectRow > sqlite3LogEst((u64)nLimit)) {
        filename->nSelectRow = sqlite3LogEst((u64)nLimit);
      }
      if (blue) {
        sqlite3VdbeJumpHere(endp, blue);
      }
      break;
    }
    case TK_EXCEPT:
    case TK_UNION: {
      int unionTab; /* Cursor number of the temp table holding result */
      u8 op = 0;    /* One of the SRT_ operations to apply to self */
      int priorOp;  /* The SRT_ operation to apply to prior selects */
      Expr *pLimit; /* Saved values of p->nLimit  */
      int blue;
      SelectDest uniondest;
      testcase(filename->op == TK_EXCEPT);
      testcase(filename->op == TK_UNION);
      priorOp = SRT_Union;
      if (priorOp == delta.eDest) { /* We can reuse a temporary table generated
                                     *by a SELECT to our
                                     ** right.
                                     */
        assert(filename->pLimit == 0); /* Not allowed on leftward elements */
        unionTab = delta.iSDParm;
      } else { /* We will need to create our own temporary table to hold the
                ** intermediate results.
                */
        unionTab = pParse->nTab++;
        assert(filename->pOrderBy == 0);
        blue = sqlite3VdbeAddOp2(endp, OP_OpenEphemeral, unionTab, 0);
        assert(filename->addrOpenEphm[0] == -1);
        filename->addrOpenEphm[0] = blue;
        findRightmost(filename)->selFlags |= SF_UsesEphemeral;
        assert(filename->pEList);
      } /* Code the SELECT statements to our left
         */
      assert(!pPrior->pOrderBy);
      sqlite3SelectDestInit(&uniondest, priorOp, unionTab);
      rc = sqlite3Select(pParse, pPrior, &uniondest);
      if (rc) {
        goto multi_select_end;
      } /* Code the current SELECT statement
         */
      if (TK_EXCEPT == filename->op) {
        op = SRT_Except;
      } else {
        assert(filename->op == TK_UNION);
        op = SRT_Union;
      }
      filename->pPrior = 0;
      pLimit = filename->pLimit;
      filename->pLimit = 0;
      uniondest.eDest = op;
      ExplainQueryPlan(
          (pParse, 1, "%s USING TEMP B-TREE", selectOpName(filename->op)));
      rc = sqlite3Select(pParse, filename, &uniondest);
      testcase(rc != SQLITE_OK); /* Query flattening in sqlite3Select() might
                                  *refill p->pOrderBy.
                                  ** Be sure to delete p->pOrderBy, therefore,
                                  *to avoid a memory leak. */
      sqlite3ExprListDelete(db, filename->pOrderBy);
      pDelete = filename->pPrior;
      filename->pPrior = pPrior;
      filename->pOrderBy = 0;
      if (TK_UNION == filename->op) {
        filename->nSelectRow =
            sqlite3LogEstAdd(filename->nSelectRow, pPrior->nSelectRow);
      }
      sqlite3ExprDelete(db, filename->pLimit);
      filename->pLimit = pLimit;
      filename->iLimit = 0;
      filename->iOffset =
          0; /* Convert the data in the temporary table into whatever form
              ** it is that we currently need.
              */
      assert(unionTab == delta.iSDParm || delta.eDest != priorOp);
      if (priorOp != delta.eDest) {
        int iCont, iBreak, iStart;
        assert(filename->pEList);
        iBreak = sqlite3VdbeMakeLabel(pParse);
        iCont = sqlite3VdbeMakeLabel(pParse);
        computeLimitRegisters(pParse, filename, iBreak);
        sqlite3VdbeAddOp2(endp, OP_Rewind, unionTab, iBreak);
        VdbeCoverage(endp);
        iStart = sqlite3VdbeCurrentAddr(endp);
        selectInnerLoop(pParse, filename, unionTab, 0, 0, &delta, iCont,
                        iBreak);
        sqlite3VdbeResolveLabel(endp, iCont);
        sqlite3VdbeAddOp2(endp, OP_Next, unionTab, iStart);
        VdbeCoverage(endp);
        sqlite3VdbeResolveLabel(endp, iBreak);
        sqlite3VdbeAddOp2(endp, OP_Close, unionTab, 0);
      }
      break;
    }
    default:
      assert(TK_INTERSECT == filename->op);
      {
        int size, k;
        int iCont, iBreak, iStart;
        Expr *pLimit;
        int blue;
        SelectDest intersectdest;
        int mm; /* INTERSECT is different from the others since it requires
                 ** two temporary tables.  Hence it has its own case.  Begin
                 ** by allocating the tables we will need.
                 */
        size = pParse->nTab++;
        k = pParse->nTab++;
        assert(filename->pOrderBy == 0);
        blue = sqlite3VdbeAddOp2(endp, OP_OpenEphemeral, size, 0);
        assert(filename->addrOpenEphm[0] == -1);
        filename->addrOpenEphm[0] = blue;
        findRightmost(filename)->selFlags |= SF_UsesEphemeral;
        assert(filename->pEList); /* Code the SELECTs to our left into temporary
                                   * table "tab1".
                                   */
        sqlite3SelectDestInit(&intersectdest, SRT_Union, size);
        rc = sqlite3Select(pParse, pPrior, &intersectdest);
        if (rc) {
          goto multi_select_end;
        } /* Code the current SELECT into temporary table "tab2"
           */
        blue = sqlite3VdbeAddOp2(endp, OP_OpenEphemeral, k, 0);
        assert(filename->addrOpenEphm[1] == -1);
        filename->addrOpenEphm[1] = blue;
        filename->pPrior = 0;
        pLimit = filename->pLimit;
        filename->pLimit = 0;
        intersectdest.iSDParm = k;
        ExplainQueryPlan(
            (pParse, 1, "%s USING TEMP B-TREE", selectOpName(filename->op)));
        rc = sqlite3Select(pParse, filename, &intersectdest);
        testcase(rc != SQLITE_OK);
        pDelete = filename->pPrior;
        filename->pPrior = pPrior;
        if (filename->nSelectRow > pPrior->nSelectRow) {
          filename->nSelectRow = pPrior->nSelectRow;
        }
        sqlite3ExprDelete(db, filename->pLimit);
        filename->pLimit = pLimit; /* Generate code to take the intersection of
                                    *the two temporary
                                    ** tables.
                                    */
        assert(filename->pEList);
        iBreak = sqlite3VdbeMakeLabel(pParse);
        iCont = sqlite3VdbeMakeLabel(pParse);
        computeLimitRegisters(pParse, filename, iBreak);
        sqlite3VdbeAddOp2(endp, OP_Rewind, size, iBreak);
        VdbeCoverage(endp);
        mm = sqlite3GetTempReg(pParse);
        iStart = sqlite3VdbeAddOp2(endp, OP_RowData, size, mm);
        sqlite3VdbeAddOp4Int(endp, OP_NotFound, k, iCont, mm, 0);
        VdbeCoverage(endp);
        sqlite3ReleaseTempReg(pParse, mm);
        selectInnerLoop(pParse, filename, size, 0, 0, &delta, iCont, iBreak);
        sqlite3VdbeResolveLabel(endp, iCont);
        sqlite3VdbeAddOp2(endp, OP_Next, size, iStart);
        VdbeCoverage(endp);
        sqlite3VdbeResolveLabel(endp, iBreak);
        sqlite3VdbeAddOp2(endp, OP_Close, k, 0);
        sqlite3VdbeAddOp2(endp, OP_Close, size, 0);
        break;
      }
    }
#ifndef SQLITE_OMIT_EXPLAIN if (0 == filename->pNext) {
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
  if (filename->selFlags & SF_UsesEphemeral) {
    int i;             /* Loop counter */
    KeyInfo *pKeyInfo; /* Collating sequence for the result set */
    Select *pLoop;     /* For looping through SELECT statements */
    CollSeq **apColl;  /* For looping through pKeyInfo->aColl[] */
    int nCol;          /* Number of columns in result set */
    assert(0 == filename->pNext);
    nCol = filename->pEList->nExpr;
    pKeyInfo = sqlite3KeyInfoAlloc(db, nCol, 1);
    if (!pKeyInfo) {
      rc = SQLITE_NOMEM_BKPT;
      goto multi_select_end;
    }
    for (i = 0, apColl = pKeyInfo->aColl; nCol > i; i++, apColl++) {
      *apColl = multiSelectCollSeq(pParse, filename, i);
      if (*apColl == 0) {
        *apColl = db->pDfltColl;
      }
    }
    pLoop = filename;
    while (true) {
      pLoop = pLoop->pPrior
    }
    sqlite3KeyInfoUnref(pKeyInfo);
  }
multi_select_end:
  pDest->iSdst = delta.iSdst;
  pDest->nSdst = delta.nSdst;
  sqlite3SelectDelete(db, pDelete);
  return rc;
}