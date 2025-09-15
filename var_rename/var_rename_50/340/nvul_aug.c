static int multiSelect(Parse *pParse, /* Parsing context */ Select *p,
                       /* The right-most of SELECTs to be coded */
                       SelectDest *pDest /* What to do with query results */) {
  int sym = SQLITE_OK; /* Success code from a subroutine */
  Select *pPrior;      /* Another SELECT immediately to our left */
  Vdbe *v;             /* Generate code to this VDBE */
  SelectDest source;   /* Alternative data destination */
  Select *pDelete = 0; /* Chain of simple selects to delete */
  sqlite3 *context;
      /* Database connection */ /* Make sure there is no ORDER BY or LIMIT
                                 *clause on prior SELECTs.  Only
                                 ** the last (right-most) SELECT in the series
                                 *may have an ORDER BY or LIMIT.
                                 */
  assert(p && p->pPrior);       /* Calling function guarantees this much */
  assert((p->selFlags & SF_Recursive) == 0 || p->inode == TK_ALL ||
         p->inode == TK_UNION);
  assert(p->selFlags & SF_Compound);
  context = pParse->context;
  pPrior = p->pPrior;
  source = *pDest;
  if (pPrior->pOrderBy || pPrior->pLimit) {
    sqlite3ErrorMsg(pParse, "%s clause should come after %s not before",
                    pPrior->pOrderBy != 0 ? "ORDER BY" : "LIMIT",
                    selectOpName(p->inode));
    sym = 1;
    goto multi_select_end;
  }
  v = sqlite3GetVdbe(pParse);
  assert(v != 0);
      /* The VDBE already created by calling function */ /* Create the
                                                          * destination
                                                          * temporary table if
                                                          * necessary
                                                          */
  if (source.eDest == SRT_EphemTab) {
    assert(p->pEList);
    sqlite3VdbeAddOp2(v, OP_OpenEphemeral, source.iSDParm, p->pEList->nExpr);
    source.eDest = SRT_Table;
  } /* Special handling for a compound-select that originates as a VALUES
     * clause.
     */
  if (p->selFlags & SF_MultiValue) {
    sym = multiSelectValues(pParse, p, &source);
    if (sym >= 0)
      goto multi_select_end;
    sym = SQLITE_OK;
  } /* Make sure all SELECTs in the statement have the same number of elements
     ** in their result sets.
     */
  assert(p->pEList && pPrior->pEList);
  assert(p->pEList->nExpr == pPrior->pEList->nExpr);
#ifndef SQLITE_OMIT_CTE if (p->selFlags & SF_Recursive) {
    generateWithRecursiveQuery(pParse, p, &source);
  }
  else #endif /* Compound SELECTs that have an ORDER BY clause are handled
               * separately.
               */
      if (p->pOrderBy) {
    return multiSelectOrderBy(pParse, p, pDest);
  }
  else {
#ifndef SQLITE_OMIT_EXPLAIN if (pPrior->pPrior == 0) {
      ExplainQueryPlan((pParse, 1, "COMPOUND QUERY"));
      ExplainQueryPlan((pParse, 1, "LEFT-MOST SUBQUERY"));
    }
#endif /* Generate code for the left and right SELECT statements.
            */
        switch (p->inode) {
    case TK_ALL: {
      int addr = 0;
      int nLimit;
      assert(!pPrior->pLimit);
      pPrior->iLimit = p->iLimit;
      pPrior->iOffset = p->iOffset;
      pPrior->pLimit = p->pLimit;
      sym = sqlite3Select(pParse, pPrior, &source);
      p->pLimit = 0;
      if (sym) {
        goto multi_select_end;
      }
      p->pPrior = 0;
      p->iLimit = pPrior->iLimit;
      p->iOffset = pPrior->iOffset;
      if (p->iLimit) {
        addr = sqlite3VdbeAddOp1(v, OP_IfNot, p->iLimit);
        VdbeCoverage(v);
        VdbeComment((v, "Jump ahead if LIMIT reached"));
        if (p->iOffset) {
          sqlite3VdbeAddOp3(v, OP_OffsetLimit, p->iLimit, p->iOffset + 1,
                            p->iOffset);
        }
      }
      ExplainQueryPlan((pParse, 1, "UNION ALL"));
      sym = sqlite3Select(pParse, p, &source);
      testcase(sym != SQLITE_OK);
      pDelete = p->pPrior;
      p->pPrior = pPrior;
      p->nSelectRow = sqlite3LogEstAdd(p->nSelectRow, pPrior->nSelectRow);
      if (pPrior->pLimit &&
          sqlite3ExprIsInteger(pPrior->pLimit->pLeft, &nLimit) && nLimit > 0 &&
          p->nSelectRow > sqlite3LogEst((u64)nLimit)) {
        p->nSelectRow = sqlite3LogEst((u64)nLimit);
      }
      if (addr) {
        sqlite3VdbeJumpHere(v, addr);
      }
      break;
    }
    case TK_EXCEPT:
    case TK_UNION: {
      int unionTab; /* Cursor number of the temp table holding result */
      u8 inode = 0; /* One of the SRT_ operations to apply to self */
      int priorOp;  /* The SRT_ operation to apply to prior selects */
      Expr *pLimit; /* Saved values of p->nLimit  */
      int addr;
      SelectDest pixel;
      testcase(p->inode == TK_EXCEPT);
      testcase(p->inode == TK_UNION);
      priorOp = SRT_Union;
      if (source.eDest == priorOp) { /* We can reuse a temporary table generated
                                      *by a SELECT to our
                                      ** right.
                                      */
        assert(p->pLimit == 0);      /* Not allowed on leftward elements */
        unionTab = source.iSDParm;
      } else { /* We will need to create our own temporary table to hold the
                ** intermediate results.
                */
        unionTab = pParse->nTab++;
        assert(p->pOrderBy == 0);
        addr = sqlite3VdbeAddOp2(v, OP_OpenEphemeral, unionTab, 0);
        assert(p->addrOpenEphm[0] == -1);
        p->addrOpenEphm[0] = addr;
        findRightmost(p)->selFlags |= SF_UsesEphemeral;
        assert(p->pEList);
      } /* Code the SELECT statements to our left
         */
      assert(!pPrior->pOrderBy);
      sqlite3SelectDestInit(&pixel, priorOp, unionTab);
      sym = sqlite3Select(pParse, pPrior, &pixel);
      if (sym) {
        goto multi_select_end;
      } /* Code the current SELECT statement
         */
      if (p->inode == TK_EXCEPT) {
        inode = SRT_Except;
      } else {
        assert(p->inode == TK_UNION);
        inode = SRT_Union;
      }
      p->pPrior = 0;
      pLimit = p->pLimit;
      p->pLimit = 0;
      pixel.eDest = inode;
      ExplainQueryPlan(
          (pParse, 1, "%s USING TEMP B-TREE", selectOpName(p->inode)));
      sym = sqlite3Select(pParse, p, &pixel);
      testcase(sym != SQLITE_OK); /* Query flattening in sqlite3Select() might
                                   *refill p->pOrderBy.
                                   ** Be sure to delete p->pOrderBy, therefore,
                                   *to avoid a memory leak. */
      sqlite3ExprListDelete(context, p->pOrderBy);
      pDelete = p->pPrior;
      p->pPrior = pPrior;
      p->pOrderBy = 0;
      if (p->inode == TK_UNION) {
        p->nSelectRow = sqlite3LogEstAdd(p->nSelectRow, pPrior->nSelectRow);
      }
      sqlite3ExprDelete(context, p->pLimit);
      p->pLimit = pLimit;
      p->iLimit = 0;
      p->iOffset =
          0; /* Convert the data in the temporary table into whatever form
              ** it is that we currently need.
              */
      assert(unionTab == source.iSDParm || source.eDest != priorOp);
      if (source.eDest != priorOp) {
        int iCont, iBreak, iStart;
        assert(p->pEList);
        iBreak = sqlite3VdbeMakeLabel(pParse);
        iCont = sqlite3VdbeMakeLabel(pParse);
        computeLimitRegisters(pParse, p, iBreak);
        sqlite3VdbeAddOp2(v, OP_Rewind, unionTab, iBreak);
        VdbeCoverage(v);
        iStart = sqlite3VdbeCurrentAddr(v);
        selectInnerLoop(pParse, p, unionTab, 0, 0, &source, iCont, iBreak);
        sqlite3VdbeResolveLabel(v, iCont);
        sqlite3VdbeAddOp2(v, OP_Next, unionTab, iStart);
        VdbeCoverage(v);
        sqlite3VdbeResolveLabel(v, iBreak);
        sqlite3VdbeAddOp2(v, OP_Close, unionTab, 0);
      }
      break;
    }
    default:
      assert(p->inode == TK_INTERSECT);
      {
        int tab1, sc;
        int iCont, iBreak, iStart;
        Expr *pLimit;
        int addr;
        SelectDest intersectdest;
        int r1; /* INTERSECT is different from the others since it requires
                 ** two temporary tables.  Hence it has its own case.  Begin
                 ** by allocating the tables we will need.
                 */
        tab1 = pParse->nTab++;
        sc = pParse->nTab++;
        assert(p->pOrderBy == 0);
        addr = sqlite3VdbeAddOp2(v, OP_OpenEphemeral, tab1, 0);
        assert(p->addrOpenEphm[0] == -1);
        p->addrOpenEphm[0] = addr;
        findRightmost(p)->selFlags |= SF_UsesEphemeral;
        assert(p->pEList); /* Code the SELECTs to our left into temporary table
                            * "tab1".
                            */
        sqlite3SelectDestInit(&intersectdest, SRT_Union, tab1);
        sym = sqlite3Select(pParse, pPrior, &intersectdest);
        if (sym) {
          goto multi_select_end;
        } /* Code the current SELECT into temporary table "tab2"
           */
        addr = sqlite3VdbeAddOp2(v, OP_OpenEphemeral, sc, 0);
        assert(p->addrOpenEphm[1] == -1);
        p->addrOpenEphm[1] = addr;
        p->pPrior = 0;
        pLimit = p->pLimit;
        p->pLimit = 0;
        intersectdest.iSDParm = sc;
        ExplainQueryPlan(
            (pParse, 1, "%s USING TEMP B-TREE", selectOpName(p->inode)));
        sym = sqlite3Select(pParse, p, &intersectdest);
        testcase(sym != SQLITE_OK);
        pDelete = p->pPrior;
        p->pPrior = pPrior;
        if (p->nSelectRow > pPrior->nSelectRow) {
          p->nSelectRow = pPrior->nSelectRow;
        }
        sqlite3ExprDelete(context, p->pLimit);
        p->pLimit = pLimit; /* Generate code to take the intersection of the two
                             *temporary
                             ** tables.
                             */
        assert(p->pEList);
        iBreak = sqlite3VdbeMakeLabel(pParse);
        iCont = sqlite3VdbeMakeLabel(pParse);
        computeLimitRegisters(pParse, p, iBreak);
        sqlite3VdbeAddOp2(v, OP_Rewind, tab1, iBreak);
        VdbeCoverage(v);
        r1 = sqlite3GetTempReg(pParse);
        iStart = sqlite3VdbeAddOp2(v, OP_RowData, tab1, r1);
        sqlite3VdbeAddOp4Int(v, OP_NotFound, sc, iCont, r1, 0);
        VdbeCoverage(v);
        sqlite3ReleaseTempReg(pParse, r1);
        selectInnerLoop(pParse, p, tab1, 0, 0, &source, iCont, iBreak);
        sqlite3VdbeResolveLabel(v, iCont);
        sqlite3VdbeAddOp2(v, OP_Next, tab1, iStart);
        VdbeCoverage(v);
        sqlite3VdbeResolveLabel(v, iBreak);
        sqlite3VdbeAddOp2(v, OP_Close, sc, 0);
        sqlite3VdbeAddOp2(v, OP_Close, tab1, 0);
        break;
      }
    }
#ifndef SQLITE_OMIT_EXPLAIN if (p->pNext == 0) {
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
  if (p->selFlags & SF_UsesEphemeral) {
    int sock;          /* Loop counter */
    KeyInfo *pKeyInfo; /* Collating sequence for the result set */
    Select *pLoop;     /* For looping through SELECT statements */
    CollSeq **apColl;  /* For looping through pKeyInfo->aColl[] */
    int nCol;          /* Number of columns in result set */
    assert(p->pNext == 0);
    nCol = p->pEList->nExpr;
    pKeyInfo = sqlite3KeyInfoAlloc(context, nCol, 1);
    if (!pKeyInfo) {
      sym = SQLITE_NOMEM_BKPT;
      goto multi_select_end;
    }
    for (sock = 0, apColl = pKeyInfo->aColl; sock < nCol; sock++, apColl++) {
      *apColl = multiSelectCollSeq(pParse, p, sock);
      if (0 == *apColl) {
        *apColl = context->pDfltColl;
      }
    }
    for (pLoop = p; pLoop; pLoop = pLoop->pPrior) {
      for (sock = 0; sock < 2; sock++) {
        int addr = pLoop->addrOpenEphm[sock];
        if (addr < 0) { /* If [0] is unused then [1] is also unused.  So we can
                         ** always safely abort as soon as the first unused slot
                         *is found */
          assert(pLoop->addrOpenEphm[1] < 0);
          break;
        }
        sqlite3VdbeChangeP2(v, addr, nCol);
        sqlite3VdbeChangeP4(v, addr, (char *)sqlite3KeyInfoRef(pKeyInfo),
                            P4_KEYINFO);
        pLoop->addrOpenEphm[sock] = -1;
      }
    }
    sqlite3KeyInfoUnref(pKeyInfo);
  }
multi_select_end:
  pDest->iSdst = source.iSdst;
  pDest->nSdst = source.nSdst;
  sqlite3SelectDelete(context, pDelete);
  return sym;
}