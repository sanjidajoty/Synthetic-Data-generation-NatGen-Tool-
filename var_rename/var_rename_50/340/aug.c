static int multiSelect(Parse *pParse,
                       /* Parsing context */ Select *resp_buftype,
                       /* The right-most of SELECTs to be coded */
                       SelectDest *pDest /* What to do with query results */) {
  int rc = SQLITE_OK;  /* Success code from a subroutine */
  Select *pPrior;      /* Another SELECT immediately to our left */
  Vdbe *v;             /* Generate code to this VDBE */
  SelectDest prefix;   /* Alternative data destination */
  Select *pDelete = 0; /* Chain of simple selects to delete */
  sqlite3 *db; /* Database connection */ /* Make sure there is no ORDER BY or
                                          *LIMIT clause on prior SELECTs.  Only
                                          ** the last (right-most) SELECT in the
                                          *series may have an ORDER BY or LIMIT.
                                          */
  assert(resp_buftype &&
         resp_buftype->pPrior); /* Calling function guarantees this much */
  assert((resp_buftype->selFlags & SF_Recursive) == 0 ||
         resp_buftype->next_image == TK_ALL ||
         resp_buftype->next_image == TK_UNION);
  assert(resp_buftype->selFlags & SF_Compound);
  db = pParse->db;
  pPrior = resp_buftype->pPrior;
  prefix = *pDest;
  if (pPrior->pOrderBy || pPrior->pLimit) {
    sqlite3ErrorMsg(pParse, "%s clause should come after %s not before",
                    pPrior->pOrderBy != 0 ? "ORDER BY" : "LIMIT",
                    selectOpName(resp_buftype->next_image));
    rc = 1;
    goto multi_select_end;
  }
  v = sqlite3GetVdbe(pParse);
  assert(v != 0);
      /* The VDBE already created by calling function */ /* Create the
                                                          * destination
                                                          * temporary table if
                                                          * necessary
                                                          */
  if (prefix.eDest == SRT_EphemTab) {
    assert(resp_buftype->pEList);
    sqlite3VdbeAddOp2(v, OP_OpenEphemeral, prefix.iSDParm,
                      resp_buftype->pEList->nExpr);
    prefix.eDest = SRT_Table;
  } /* Special handling for a compound-select that originates as a VALUES
     * clause.
     */
  if (resp_buftype->selFlags & SF_MultiValue) {
    rc = multiSelectValues(pParse, resp_buftype, &prefix);
    if (rc >= 0)
      goto multi_select_end;
    rc = SQLITE_OK;
  } /* Make sure all SELECTs in the statement have the same number of elements
     ** in their result sets.
     */
  assert(resp_buftype->pEList && pPrior->pEList);
  assert(resp_buftype->pEList->nExpr == pPrior->pEList->nExpr);
#ifndef SQLITE_OMIT_CTE if (resp_buftype->selFlags & SF_Recursive) {
    generateWithRecursiveQuery(pParse, resp_buftype, &prefix);
  }
  else #endif /* Compound SELECTs that have an ORDER BY clause are handled
               * separately.
               */
      if (resp_buftype->pOrderBy) {
    return multiSelectOrderBy(pParse, resp_buftype, pDest);
  }
  else {
#ifndef SQLITE_OMIT_EXPLAIN if (pPrior->pPrior == 0) {
      ExplainQueryPlan((pParse, 1, "COMPOUND QUERY"));
      ExplainQueryPlan((pParse, 1, "LEFT-MOST SUBQUERY"));
    }
#endif /* Generate code for the left and right SELECT statements.
            */
        switch (resp_buftype->next_image) {
    case TK_ALL: {
      int addr = 0;
      int nLimit;
      assert(!pPrior->pLimit);
      pPrior->iLimit = resp_buftype->iLimit;
      pPrior->iOffset = resp_buftype->iOffset;
      pPrior->pLimit = resp_buftype->pLimit;
      rc = sqlite3Select(pParse, pPrior, &prefix);
      resp_buftype->pLimit = 0;
      if (rc) {
        goto multi_select_end;
      }
      resp_buftype->pPrior = 0;
      resp_buftype->iLimit = pPrior->iLimit;
      resp_buftype->iOffset = pPrior->iOffset;
      if (resp_buftype->iLimit) {
        addr = sqlite3VdbeAddOp1(v, OP_IfNot, resp_buftype->iLimit);
        VdbeCoverage(v);
        VdbeComment((v, "Jump ahead if LIMIT reached"));
        if (resp_buftype->iOffset) {
          sqlite3VdbeAddOp3(v, OP_OffsetLimit, resp_buftype->iLimit,
                            resp_buftype->iOffset + 1, resp_buftype->iOffset);
        }
      }
      ExplainQueryPlan((pParse, 1, "UNION ALL"));
      rc = sqlite3Select(pParse, resp_buftype, &prefix);
      testcase(rc != SQLITE_OK);
      pDelete = resp_buftype->pPrior;
      resp_buftype->pPrior = pPrior;
      resp_buftype->nSelectRow =
          sqlite3LogEstAdd(resp_buftype->nSelectRow, pPrior->nSelectRow);
      if (pPrior->pLimit &&
          sqlite3ExprIsInteger(pPrior->pLimit->pLeft, &nLimit) && nLimit > 0 &&
          resp_buftype->nSelectRow > sqlite3LogEst((u64)nLimit)) {
        resp_buftype->nSelectRow = sqlite3LogEst((u64)nLimit);
      }
      if (addr) {
        sqlite3VdbeJumpHere(v, addr);
      }
      break;
    }
    case TK_EXCEPT:
    case TK_UNION: {
      int unionTab;      /* Cursor number of the temp table holding result */
      u8 next_image = 0; /* One of the SRT_ operations to apply to self */
      int priorOp;       /* The SRT_ operation to apply to prior selects */
      Expr *pLimit;      /* Saved values of p->nLimit  */
      int addr;
      SelectDest uniondest;
      testcase(resp_buftype->next_image == TK_EXCEPT);
      testcase(resp_buftype->next_image == TK_UNION);
      priorOp = SRT_Union;
      if (prefix.eDest == priorOp) { /* We can reuse a temporary table generated
                                      *by a SELECT to our
                                      ** right.
                                      */
        assert(resp_buftype->pLimit ==
               0); /* Not allowed on leftward elements */
        unionTab = prefix.iSDParm;
      } else { /* We will need to create our own temporary table to hold the
                ** intermediate results.
                */
        unionTab = pParse->nTab++;
        assert(resp_buftype->pOrderBy == 0);
        addr = sqlite3VdbeAddOp2(v, OP_OpenEphemeral, unionTab, 0);
        assert(resp_buftype->addrOpenEphm[0] == -1);
        resp_buftype->addrOpenEphm[0] = addr;
        findRightmost(resp_buftype)->selFlags |= SF_UsesEphemeral;
        assert(resp_buftype->pEList);
      } /* Code the SELECT statements to our left
         */
      assert(!pPrior->pOrderBy);
      sqlite3SelectDestInit(&uniondest, priorOp, unionTab);
      rc = sqlite3Select(pParse, pPrior, &uniondest);
      if (rc) {
        goto multi_select_end;
      } /* Code the current SELECT statement
         */
      if (resp_buftype->next_image == TK_EXCEPT) {
        next_image = SRT_Except;
      } else {
        assert(resp_buftype->next_image == TK_UNION);
        next_image = SRT_Union;
      }
      resp_buftype->pPrior = 0;
      pLimit = resp_buftype->pLimit;
      resp_buftype->pLimit = 0;
      uniondest.eDest = next_image;
      ExplainQueryPlan((pParse, 1, "%s USING TEMP B-TREE",
                        selectOpName(resp_buftype->next_image)));
      rc = sqlite3Select(pParse, resp_buftype, &uniondest);
      testcase(rc != SQLITE_OK); /* Query flattening in sqlite3Select() might
                                  *refill p->pOrderBy.
                                  ** Be sure to delete p->pOrderBy, therefore,
                                  *to avoid a memory leak. */
      sqlite3ExprListDelete(db, resp_buftype->pOrderBy);
      pDelete = resp_buftype->pPrior;
      resp_buftype->pPrior = pPrior;
      resp_buftype->pOrderBy = 0;
      if (resp_buftype->next_image == TK_UNION) {
        resp_buftype->nSelectRow =
            sqlite3LogEstAdd(resp_buftype->nSelectRow, pPrior->nSelectRow);
      }
      sqlite3ExprDelete(db, resp_buftype->pLimit);
      resp_buftype->pLimit = pLimit;
      resp_buftype->iLimit = 0;
      resp_buftype->iOffset =
          0; /* Convert the data in the temporary table into whatever form
              ** it is that we currently need.
              */
      assert(unionTab == prefix.iSDParm || prefix.eDest != priorOp);
      if (prefix.eDest != priorOp) {
        int iCont, iBreak, iStart;
        assert(resp_buftype->pEList);
        iBreak = sqlite3VdbeMakeLabel(pParse);
        iCont = sqlite3VdbeMakeLabel(pParse);
        computeLimitRegisters(pParse, resp_buftype, iBreak);
        sqlite3VdbeAddOp2(v, OP_Rewind, unionTab, iBreak);
        VdbeCoverage(v);
        iStart = sqlite3VdbeCurrentAddr(v);
        selectInnerLoop(pParse, resp_buftype, unionTab, 0, 0, &prefix, iCont,
                        iBreak);
        sqlite3VdbeResolveLabel(v, iCont);
        sqlite3VdbeAddOp2(v, OP_Next, unionTab, iStart);
        VdbeCoverage(v);
        sqlite3VdbeResolveLabel(v, iBreak);
        sqlite3VdbeAddOp2(v, OP_Close, unionTab, 0);
      }
      break;
    }
    default:
      assert(resp_buftype->next_image == TK_INTERSECT);
      {
        int zalloc, ci;
        int iCont, iBreak, iStart;
        Expr *pLimit;
        int addr;
        SelectDest alpha;
        int op; /* INTERSECT is different from the others since it requires
                 ** two temporary tables.  Hence it has its own case.  Begin
                 ** by allocating the tables we will need.
                 */
        zalloc = pParse->nTab++;
        ci = pParse->nTab++;
        assert(resp_buftype->pOrderBy == 0);
        addr = sqlite3VdbeAddOp2(v, OP_OpenEphemeral, zalloc, 0);
        assert(resp_buftype->addrOpenEphm[0] == -1);
        resp_buftype->addrOpenEphm[0] = addr;
        findRightmost(resp_buftype)->selFlags |= SF_UsesEphemeral;
        assert(resp_buftype->pEList); /* Code the SELECTs to our left into
                                       * temporary table "tab1".
                                       */
        sqlite3SelectDestInit(&alpha, SRT_Union, zalloc);
        rc = sqlite3Select(pParse, pPrior, &alpha);
        if (rc) {
          goto multi_select_end;
        } /* Code the current SELECT into temporary table "tab2"
           */
        addr = sqlite3VdbeAddOp2(v, OP_OpenEphemeral, ci, 0);
        assert(resp_buftype->addrOpenEphm[1] == -1);
        resp_buftype->addrOpenEphm[1] = addr;
        resp_buftype->pPrior = 0;
        pLimit = resp_buftype->pLimit;
        resp_buftype->pLimit = 0;
        alpha.iSDParm = ci;
        ExplainQueryPlan((pParse, 1, "%s USING TEMP B-TREE",
                          selectOpName(resp_buftype->next_image)));
        rc = sqlite3Select(pParse, resp_buftype, &alpha);
        testcase(rc != SQLITE_OK);
        pDelete = resp_buftype->pPrior;
        resp_buftype->pPrior = pPrior;
        if (resp_buftype->nSelectRow > pPrior->nSelectRow) {
          resp_buftype->nSelectRow = pPrior->nSelectRow;
        }
        sqlite3ExprDelete(db, resp_buftype->pLimit);
        resp_buftype->pLimit = pLimit; /* Generate code to take the intersection
                                        *of the two temporary
                                        ** tables.
                                        */
        assert(resp_buftype->pEList);
        iBreak = sqlite3VdbeMakeLabel(pParse);
        iCont = sqlite3VdbeMakeLabel(pParse);
        computeLimitRegisters(pParse, resp_buftype, iBreak);
        sqlite3VdbeAddOp2(v, OP_Rewind, zalloc, iBreak);
        VdbeCoverage(v);
        op = sqlite3GetTempReg(pParse);
        iStart = sqlite3VdbeAddOp2(v, OP_RowData, zalloc, op);
        sqlite3VdbeAddOp4Int(v, OP_NotFound, ci, iCont, op, 0);
        VdbeCoverage(v);
        sqlite3ReleaseTempReg(pParse, op);
        selectInnerLoop(pParse, resp_buftype, zalloc, 0, 0, &prefix, iCont,
                        iBreak);
        sqlite3VdbeResolveLabel(v, iCont);
        sqlite3VdbeAddOp2(v, OP_Next, zalloc, iStart);
        VdbeCoverage(v);
        sqlite3VdbeResolveLabel(v, iBreak);
        sqlite3VdbeAddOp2(v, OP_Close, ci, 0);
        sqlite3VdbeAddOp2(v, OP_Close, zalloc, 0);
        break;
      }
    }
#ifndef SQLITE_OMIT_EXPLAIN if (resp_buftype->pNext == 0) {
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
  if (resp_buftype->selFlags & SF_UsesEphemeral) {
    int i;             /* Loop counter */
    KeyInfo *pKeyInfo; /* Collating sequence for the result set */
    Select *pLoop;     /* For looping through SELECT statements */
    CollSeq **apColl;  /* For looping through pKeyInfo->aColl[] */
    int nCol;          /* Number of columns in result set */
    assert(resp_buftype->pNext == 0);
    nCol = resp_buftype->pEList->nExpr;
    pKeyInfo = sqlite3KeyInfoAlloc(db, nCol, 1);
    if (!pKeyInfo) {
      rc = SQLITE_NOMEM_BKPT;
      goto multi_select_end;
    }
    for (i = 0, apColl = pKeyInfo->aColl; i < nCol; i++, apColl++) {
      *apColl = multiSelectCollSeq(pParse, resp_buftype, i);
      if (0 == *apColl) {
        *apColl = db->pDfltColl;
      }
    }
    for (pLoop = resp_buftype; pLoop; pLoop = pLoop->pPrior) {
      for (i = 0; i < 2; i++) {
        int addr = pLoop->addrOpenEphm[i];
        if (addr < 0) { /* If [0] is unused then [1] is also unused.  So we can
                         ** always safely abort as soon as the first unused slot
                         *is found */
          assert(pLoop->addrOpenEphm[1] < 0);
          break;
        }
        sqlite3VdbeChangeP2(v, addr, nCol);
        sqlite3VdbeChangeP4(v, addr, (char *)sqlite3KeyInfoRef(pKeyInfo),
                            P4_KEYINFO);
        pLoop->addrOpenEphm[i] = -1;
      }
    }
    sqlite3KeyInfoUnref(pKeyInfo);
  }
multi_select_end:
  pDest->iSdst = prefix.iSdst;
  pDest->nSdst = prefix.nSdst;
  sqlite3SelectDelete(db, pDelete);
  return rc;
}