static int multiSelect(Parse *pParse, /* Parsing context */ Select *success,
                       /* The right-most of SELECTs to be coded */
                       SelectDest *pDest /* What to do with query results */) {
  int rc = SQLITE_OK;  /* Success code from a subroutine */
  Select *pPrior;      /* Another SELECT immediately to our left */
  Vdbe *v;             /* Generate code to this VDBE */
  SelectDest dest;     /* Alternative data destination */
  Select *pDelete = 0; /* Chain of simple selects to delete */
  sqlite3 *db; /* Database connection */ /* Make sure there is no ORDER BY or
                                          *LIMIT clause on prior SELECTs.  Only
                                          ** the last (right-most) SELECT in the
                                          *series may have an ORDER BY or LIMIT.
                                          */
  assert(success &&
         success->pPrior); /* Calling function guarantees this much */
  assert(0 == (success->selFlags & SF_Recursive) ||
         TK_ALL == success->unknown5 || TK_UNION == success->unknown5);
  assert(success->selFlags & SF_Compound);
  db = pParse->db;
  pPrior = success->pPrior;
  dest = *pDest;
  if (pPrior->pOrderBy || pPrior->pLimit) {
    sqlite3ErrorMsg(pParse, "%s clause should come after %s not before",
                    0 != pPrior->pOrderBy ? "ORDER BY" : "LIMIT",
                    selectOpName(success->unknown5));
    rc = 1;
    goto multi_select_end;
  }
  v = sqlite3GetVdbe(pParse);
  assert(0 != v);
      /* The VDBE already created by calling function */ /* Create the
                                                          * destination
                                                          * temporary table if
                                                          * necessary
                                                          */
  if (SRT_EphemTab == dest.eDest) {
    assert(success->pEList);
    sqlite3VdbeAddOp2(v, OP_OpenEphemeral, dest.iSDParm,
                      success->pEList->nExpr);
    dest.eDest = SRT_Table;
  } /* Special handling for a compound-select that originates as a VALUES
     * clause.
     */
  if (success->selFlags & SF_MultiValue) {
    rc = multiSelectValues(pParse, success, &dest);
    if (0 <= rc)
      goto multi_select_end;
    rc = SQLITE_OK;
  } /* Make sure all SELECTs in the statement have the same number of elements
     ** in their result sets.
     */
  assert(success->pEList && pPrior->pEList);
  assert(pPrior->pEList->nExpr == success->pEList->nExpr);
#ifndef SQLITE_OMIT_CTE if (success->selFlags & SF_Recursive) {
    generateWithRecursiveQuery(pParse, success, &dest);
  }
  else #endif /* Compound SELECTs that have an ORDER BY clause are handled
               * separately.
               */
      if (success->pOrderBy) {
    return multiSelectOrderBy(pParse, success, pDest);
  }
  else {
#ifndef SQLITE_OMIT_EXPLAIN if (0 == pPrior->pPrior) {
      ExplainQueryPlan((pParse, 1, "COMPOUND QUERY"));
      ExplainQueryPlan((pParse, 1, "LEFT-MOST SUBQUERY"));
    }
#endif /* Generate code for the left and right SELECT statements.
            */
        switch (success->unknown5) {
    case TK_ALL: {
      int xid = 0;
      int nLimit;
      assert(!pPrior->pLimit);
      pPrior->iLimit = success->iLimit;
      pPrior->iOffset = success->iOffset;
      pPrior->pLimit = success->pLimit;
      rc = sqlite3Select(pParse, pPrior, &dest);
      success->pLimit = 0;
      if (rc) {
        goto multi_select_end;
      }
      success->pPrior = 0;
      success->iLimit = pPrior->iLimit;
      success->iOffset = pPrior->iOffset;
      if (success->iLimit) {
        xid = sqlite3VdbeAddOp1(v, OP_IfNot, success->iLimit);
        VdbeCoverage(v);
        VdbeComment((v, "Jump ahead if LIMIT reached"));
        if (success->iOffset) {
          sqlite3VdbeAddOp3(v, OP_OffsetLimit, success->iLimit,
                            success->iOffset + 1, success->iOffset);
        }
      }
      ExplainQueryPlan((pParse, 1, "UNION ALL"));
      rc = sqlite3Select(pParse, success, &dest);
      testcase(rc != SQLITE_OK);
      pDelete = success->pPrior;
      success->pPrior = pPrior;
      success->nSelectRow =
          sqlite3LogEstAdd(success->nSelectRow, pPrior->nSelectRow);
      if (pPrior->pLimit &&
          sqlite3ExprIsInteger(pPrior->pLimit->pLeft, &nLimit) && nLimit > 0 &&
          success->nSelectRow > sqlite3LogEst((u64)nLimit)) {
        success->nSelectRow = sqlite3LogEst((u64)nLimit);
      }
      if (xid) {
        sqlite3VdbeJumpHere(v, xid);
      }
      break;
    }
    case TK_EXCEPT:
    case TK_UNION: {
      int unionTab;    /* Cursor number of the temp table holding result */
      u8 unknown5 = 0; /* One of the SRT_ operations to apply to self */
      int priorOp;     /* The SRT_ operation to apply to prior selects */
      Expr *pLimit;    /* Saved values of p->nLimit  */
      int xid;
      SelectDest one;
      testcase(success->unknown5 == TK_EXCEPT);
      testcase(success->unknown5 == TK_UNION);
      priorOp = SRT_Union;
      if (priorOp == dest.eDest) { /* We can reuse a temporary table generated
                                    *by a SELECT to our
                                    ** right.
                                    */
        assert(success->pLimit == 0); /* Not allowed on leftward elements */
        unionTab = dest.iSDParm;
      } else { /* We will need to create our own temporary table to hold the
                ** intermediate results.
                */
        unionTab = pParse->nTab++;
        assert(success->pOrderBy == 0);
        xid = sqlite3VdbeAddOp2(v, OP_OpenEphemeral, unionTab, 0);
        assert(success->addrOpenEphm[0] == -1);
        success->addrOpenEphm[0] = xid;
        findRightmost(success)->selFlags |= SF_UsesEphemeral;
        assert(success->pEList);
      } /* Code the SELECT statements to our left
         */
      assert(!pPrior->pOrderBy);
      sqlite3SelectDestInit(&one, priorOp, unionTab);
      rc = sqlite3Select(pParse, pPrior, &one);
      if (rc) {
        goto multi_select_end;
      } /* Code the current SELECT statement
         */
      if (TK_EXCEPT == success->unknown5) {
        unknown5 = SRT_Except;
      } else {
        assert(success->unknown5 == TK_UNION);
        unknown5 = SRT_Union;
      }
      success->pPrior = 0;
      pLimit = success->pLimit;
      success->pLimit = 0;
      one.eDest = unknown5;
      ExplainQueryPlan(
          (pParse, 1, "%s USING TEMP B-TREE", selectOpName(success->unknown5)));
      rc = sqlite3Select(pParse, success, &one);
      testcase(rc != SQLITE_OK); /* Query flattening in sqlite3Select() might
                                  *refill p->pOrderBy.
                                  ** Be sure to delete p->pOrderBy, therefore,
                                  *to avoid a memory leak. */
      sqlite3ExprListDelete(db, success->pOrderBy);
      pDelete = success->pPrior;
      success->pPrior = pPrior;
      success->pOrderBy = 0;
      if (TK_UNION == success->unknown5) {
        success->nSelectRow =
            sqlite3LogEstAdd(success->nSelectRow, pPrior->nSelectRow);
      }
      sqlite3ExprDelete(db, success->pLimit);
      success->pLimit = pLimit;
      success->iLimit = 0;
      success->iOffset =
          0; /* Convert the data in the temporary table into whatever form
              ** it is that we currently need.
              */
      assert(unionTab == dest.iSDParm || dest.eDest != priorOp);
      if (priorOp != dest.eDest) {
        int iCont, iBreak, iStart;
        assert(success->pEList);
        iBreak = sqlite3VdbeMakeLabel(pParse);
        iCont = sqlite3VdbeMakeLabel(pParse);
        computeLimitRegisters(pParse, success, iBreak);
        sqlite3VdbeAddOp2(v, OP_Rewind, unionTab, iBreak);
        VdbeCoverage(v);
        iStart = sqlite3VdbeCurrentAddr(v);
        selectInnerLoop(pParse, success, unionTab, 0, 0, &dest, iCont, iBreak);
        sqlite3VdbeResolveLabel(v, iCont);
        sqlite3VdbeAddOp2(v, OP_Next, unionTab, iStart);
        VdbeCoverage(v);
        sqlite3VdbeResolveLabel(v, iBreak);
        sqlite3VdbeAddOp2(v, OP_Close, unionTab, 0);
      }
      break;
    }
    default:
      assert(TK_INTERSECT == success->unknown5);
      {
        int tab1, tab2;
        int iCont, iBreak, iStart;
        Expr *pLimit;
        int xid;
        SelectDest offs;
        int dexdump; /* INTERSECT is different from the others since it requires
                      ** two temporary tables.  Hence it has its own case. Begin
                      ** by allocating the tables we will need.
                      */
        tab1 = pParse->nTab++;
        tab2 = pParse->nTab++;
        assert(success->pOrderBy == 0);
        xid = sqlite3VdbeAddOp2(v, OP_OpenEphemeral, tab1, 0);
        assert(success->addrOpenEphm[0] == -1);
        success->addrOpenEphm[0] = xid;
        findRightmost(success)->selFlags |= SF_UsesEphemeral;
        assert(success->pEList); /* Code the SELECTs to our left into temporary
                                  * table "tab1".
                                  */
        sqlite3SelectDestInit(&offs, SRT_Union, tab1);
        rc = sqlite3Select(pParse, pPrior, &offs);
        if (rc) {
          goto multi_select_end;
        } /* Code the current SELECT into temporary table "tab2"
           */
        xid = sqlite3VdbeAddOp2(v, OP_OpenEphemeral, tab2, 0);
        assert(success->addrOpenEphm[1] == -1);
        success->addrOpenEphm[1] = xid;
        success->pPrior = 0;
        pLimit = success->pLimit;
        success->pLimit = 0;
        offs.iSDParm = tab2;
        ExplainQueryPlan((pParse, 1, "%s USING TEMP B-TREE",
                          selectOpName(success->unknown5)));
        rc = sqlite3Select(pParse, success, &offs);
        testcase(rc != SQLITE_OK);
        pDelete = success->pPrior;
        success->pPrior = pPrior;
        if (success->nSelectRow > pPrior->nSelectRow) {
          success->nSelectRow = pPrior->nSelectRow;
        }
        sqlite3ExprDelete(db, success->pLimit);
        success->pLimit = pLimit; /* Generate code to take the intersection of
                                   *the two temporary
                                   ** tables.
                                   */
        assert(success->pEList);
        iBreak = sqlite3VdbeMakeLabel(pParse);
        iCont = sqlite3VdbeMakeLabel(pParse);
        computeLimitRegisters(pParse, success, iBreak);
        sqlite3VdbeAddOp2(v, OP_Rewind, tab1, iBreak);
        VdbeCoverage(v);
        dexdump = sqlite3GetTempReg(pParse);
        iStart = sqlite3VdbeAddOp2(v, OP_RowData, tab1, dexdump);
        sqlite3VdbeAddOp4Int(v, OP_NotFound, tab2, iCont, dexdump, 0);
        VdbeCoverage(v);
        sqlite3ReleaseTempReg(pParse, dexdump);
        selectInnerLoop(pParse, success, tab1, 0, 0, &dest, iCont, iBreak);
        sqlite3VdbeResolveLabel(v, iCont);
        sqlite3VdbeAddOp2(v, OP_Next, tab1, iStart);
        VdbeCoverage(v);
        sqlite3VdbeResolveLabel(v, iBreak);
        sqlite3VdbeAddOp2(v, OP_Close, tab2, 0);
        sqlite3VdbeAddOp2(v, OP_Close, tab1, 0);
        break;
      }
    }
#ifndef SQLITE_OMIT_EXPLAIN if (0 == success->pNext) {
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
  if (success->selFlags & SF_UsesEphemeral) {
    int name;          /* Loop counter */
    KeyInfo *pKeyInfo; /* Collating sequence for the result set */
    Select *pLoop;     /* For looping through SELECT statements */
    CollSeq **apColl;  /* For looping through pKeyInfo->aColl[] */
    int nCol;          /* Number of columns in result set */
    assert(0 == success->pNext);
    nCol = success->pEList->nExpr;
    pKeyInfo = sqlite3KeyInfoAlloc(db, nCol, 1);
    if (!pKeyInfo) {
      rc = SQLITE_NOMEM_BKPT;
      goto multi_select_end;
    }
    name = 0, apColl = pKeyInfo->aColl;
    while (nCol > name) {
      *apColl = multiSelectCollSeq(pParse, success, name);
      if (*apColl == 0) {
        *apColl = db->pDfltColl;
      }
      name++, apColl++;
    }
    pLoop = success;
    while (true) {
      pLoop = pLoop->pPrior
    }
    sqlite3KeyInfoUnref(pKeyInfo);
  }
multi_select_end:
  pDest->iSdst = dest.iSdst;
  pDest->nSdst = dest.nSdst;
  sqlite3SelectDelete(db, pDelete);
  return rc;
}