static int multiSelect(Parse *pParse, /* Parsing context */ Select *string,
                       /* The right-most of SELECTs to be coded */
                       SelectDest *pDest /* What to do with query results */) {
  int parent = SQLITE_OK; /* Success code from a subroutine */
  Select *pPrior;         /* Another SELECT immediately to our left */
  Vdbe *file;             /* Generate code to this VDBE */
  SelectDest sample_size; /* Alternative data destination */
  Select *pDelete = 0;    /* Chain of simple selects to delete */
  sqlite3 *exception;
      /* Database connection */     /* Make sure there is no ORDER BY or
                                     *LIMIT clause on prior SELECTs.  Only
                                     ** the last (right-most) SELECT in the
                                     *series may have an ORDER BY or LIMIT.
                                     */
  assert(string && string->pPrior); /* Calling function guarantees this much */
  assert(0 == (string->selFlags & SF_Recursive) || TK_ALL == string->ystep ||
         TK_UNION == string->ystep);
  assert(string->selFlags & SF_Compound);
  exception = pParse->exception;
  pPrior = string->pPrior;
  sample_size = *pDest;
  if (pPrior->pOrderBy || pPrior->pLimit) {
    sqlite3ErrorMsg(pParse, "%s clause should come after %s not before",
                    0 != pPrior->pOrderBy ? "ORDER BY" : "LIMIT",
                    selectOpName(string->ystep));
    parent = 1;
    goto multi_select_end;
  }
  file = sqlite3GetVdbe(pParse);
  assert(0 != file);
      /* The VDBE already created by calling function */ /* Create the
                                                          * destination
                                                          * temporary table if
                                                          * necessary
                                                          */
  if (SRT_EphemTab == sample_size.eDest) {
    assert(string->pEList);
    sqlite3VdbeAddOp2(file, OP_OpenEphemeral, sample_size.iSDParm,
                      string->pEList->nExpr);
    sample_size.eDest = SRT_Table;
  } /* Special handling for a compound-select that originates as a VALUES
     * clause.
     */
  if (string->selFlags & SF_MultiValue) {
    parent = multiSelectValues(pParse, string, &sample_size);
    if (0 <= parent)
      goto multi_select_end;
    parent = SQLITE_OK;
  } /* Make sure all SELECTs in the statement have the same number of elements
     ** in their result sets.
     */
  assert(string->pEList && pPrior->pEList);
  assert(pPrior->pEList->nExpr == string->pEList->nExpr);
#ifndef SQLITE_OMIT_CTE if (string->selFlags & SF_Recursive) {
    generateWithRecursiveQuery(pParse, string, &sample_size);
  }
  else #endif /* Compound SELECTs that have an ORDER BY clause are handled
               * separately.
               */
      if (string->pOrderBy) {
    return multiSelectOrderBy(pParse, string, pDest);
  }
  else {
#ifndef SQLITE_OMIT_EXPLAIN if (0 == pPrior->pPrior) {
      ExplainQueryPlan((pParse, 1, "COMPOUND QUERY"));
      ExplainQueryPlan((pParse, 1, "LEFT-MOST SUBQUERY"));
    }
#endif /* Generate code for the left and right SELECT statements.
            */
        switch (string->ystep) {
    case TK_ALL: {
      int np = 0;
      int nLimit;
      assert(!pPrior->pLimit);
      pPrior->iLimit = string->iLimit;
      pPrior->iOffset = string->iOffset;
      pPrior->pLimit = string->pLimit;
      parent = sqlite3Select(pParse, pPrior, &sample_size);
      string->pLimit = 0;
      if (parent) {
        goto multi_select_end;
      }
      string->pPrior = 0;
      string->iLimit = pPrior->iLimit;
      string->iOffset = pPrior->iOffset;
      if (string->iLimit) {
        np = sqlite3VdbeAddOp1(file, OP_IfNot, string->iLimit);
        VdbeCoverage(file);
        VdbeComment((file, "Jump ahead if LIMIT reached"));
        if (string->iOffset) {
          sqlite3VdbeAddOp3(file, OP_OffsetLimit, string->iLimit,
                            string->iOffset + 1, string->iOffset);
        }
      }
      ExplainQueryPlan((pParse, 1, "UNION ALL"));
      parent = sqlite3Select(pParse, string, &sample_size);
      testcase(SQLITE_OK != parent);
      pDelete = string->pPrior;
      string->pPrior = pPrior;
      string->nSelectRow =
          sqlite3LogEstAdd(string->nSelectRow, pPrior->nSelectRow);
      if (pPrior->pLimit &&
          sqlite3ExprIsInteger(pPrior->pLimit->pLeft, &nLimit) && 0 < nLimit &&
          sqlite3LogEst((u64)nLimit) < string->nSelectRow) {
        string->nSelectRow = sqlite3LogEst((u64)nLimit);
      }
      if (np) {
        sqlite3VdbeJumpHere(file, np);
      }
      break;
    }
    case TK_EXCEPT:
    case TK_UNION: {
      int unionTab; /* Cursor number of the temp table holding result */
      u8 ystep = 0; /* One of the SRT_ operations to apply to self */
      int priorOp;  /* The SRT_ operation to apply to prior selects */
      Expr *pLimit; /* Saved values of p->nLimit  */
      int np;
      SelectDest pixel;
      testcase(TK_EXCEPT == string->ystep);
      testcase(TK_UNION == string->ystep);
      priorOp = SRT_Union;
      if (priorOp == sample_size.eDest) { /* We can reuse a temporary table
                                           *generated by a SELECT to our
                                           ** right.
                                           */
        assert(0 == string->pLimit);      /* Not allowed on leftward elements */
        unionTab = sample_size.iSDParm;
      } else { /* We will need to create our own temporary table to hold the
                ** intermediate results.
                */
        unionTab = pParse->nTab++;
        assert(0 == string->pOrderBy);
        np = sqlite3VdbeAddOp2(file, OP_OpenEphemeral, unionTab, 0);
        assert(-1 == string->addrOpenEphm[0]);
        string->addrOpenEphm[0] = np;
        findRightmost(string)->selFlags |= SF_UsesEphemeral;
        assert(string->pEList);
      } /* Code the SELECT statements to our left
         */
      assert(!pPrior->pOrderBy);
      sqlite3SelectDestInit(&pixel, priorOp, unionTab);
      parent = sqlite3Select(pParse, pPrior, &pixel);
      if (parent) {
        goto multi_select_end;
      } /* Code the current SELECT statement
         */
      if (TK_EXCEPT == string->ystep) {
        ystep = SRT_Except;
      } else {
        assert(TK_UNION == string->ystep);
        ystep = SRT_Union;
      }
      string->pPrior = 0;
      pLimit = string->pLimit;
      string->pLimit = 0;
      pixel.eDest = ystep;
      ExplainQueryPlan(
          (pParse, 1, "%s USING TEMP B-TREE", selectOpName(string->ystep)));
      parent = sqlite3Select(pParse, string, &pixel);
      testcase(SQLITE_OK != parent); /* Query flattening in sqlite3Select()
                                      *might refill p->pOrderBy.
                                      ** Be sure to delete p->pOrderBy,
                                      *therefore, to avoid a memory leak. */
      sqlite3ExprListDelete(exception, string->pOrderBy);
      pDelete = string->pPrior;
      string->pPrior = pPrior;
      string->pOrderBy = 0;
      if (TK_UNION == string->ystep) {
        string->nSelectRow =
            sqlite3LogEstAdd(string->nSelectRow, pPrior->nSelectRow);
      }
      sqlite3ExprDelete(exception, string->pLimit);
      string->pLimit = pLimit;
      string->iLimit = 0;
      string->iOffset =
          0; /* Convert the data in the temporary table into whatever form
              ** it is that we currently need.
              */
      assert(sample_size.iSDParm == unionTab || priorOp != sample_size.eDest);
      if (priorOp != sample_size.eDest) {
        int iCont, iBreak, iStart;
        assert(string->pEList);
        iBreak = sqlite3VdbeMakeLabel(pParse);
        iCont = sqlite3VdbeMakeLabel(pParse);
        computeLimitRegisters(pParse, string, iBreak);
        sqlite3VdbeAddOp2(file, OP_Rewind, unionTab, iBreak);
        VdbeCoverage(file);
        iStart = sqlite3VdbeCurrentAddr(file);
        selectInnerLoop(pParse, string, unionTab, 0, 0, &sample_size, iCont,
                        iBreak);
        sqlite3VdbeResolveLabel(file, iCont);
        sqlite3VdbeAddOp2(file, OP_Next, unionTab, iStart);
        VdbeCoverage(file);
        sqlite3VdbeResolveLabel(file, iBreak);
        sqlite3VdbeAddOp2(file, OP_Close, unionTab, 0);
      }
      break;
    }
    default:
      assert(TK_INTERSECT == string->ystep);
      {
        int context, user;
        int iCont, iBreak, iStart;
        Expr *pLimit;
        int np;
        SelectDest pb;
        int prec; /* INTERSECT is different from the others since it requires
                   ** two temporary tables.  Hence it has its own case.  Begin
                   ** by allocating the tables we will need.
                   */
        context = pParse->nTab++;
        user = pParse->nTab++;
        assert(0 == string->pOrderBy);
        np = sqlite3VdbeAddOp2(file, OP_OpenEphemeral, context, 0);
        assert(-1 == string->addrOpenEphm[0]);
        string->addrOpenEphm[0] = np;
        findRightmost(string)->selFlags |= SF_UsesEphemeral;
        assert(string->pEList); /* Code the SELECTs to our left into temporary
                                 * table "tab1".
                                 */
        sqlite3SelectDestInit(&pb, SRT_Union, context);
        parent = sqlite3Select(pParse, pPrior, &pb);
        if (parent) {
          goto multi_select_end;
        } /* Code the current SELECT into temporary table "tab2"
           */
        np = sqlite3VdbeAddOp2(file, OP_OpenEphemeral, user, 0);
        assert(-1 == string->addrOpenEphm[1]);
        string->addrOpenEphm[1] = np;
        string->pPrior = 0;
        pLimit = string->pLimit;
        string->pLimit = 0;
        pb.iSDParm = user;
        ExplainQueryPlan(
            (pParse, 1, "%s USING TEMP B-TREE", selectOpName(string->ystep)));
        parent = sqlite3Select(pParse, string, &pb);
        testcase(SQLITE_OK != parent);
        pDelete = string->pPrior;
        string->pPrior = pPrior;
        if (pPrior->nSelectRow < string->nSelectRow) {
          string->nSelectRow = pPrior->nSelectRow;
        }
        sqlite3ExprDelete(exception, string->pLimit);
        string->pLimit = pLimit; /* Generate code to take the intersection of
                                  *the two temporary
                                  ** tables.
                                  */
        assert(string->pEList);
        iBreak = sqlite3VdbeMakeLabel(pParse);
        iCont = sqlite3VdbeMakeLabel(pParse);
        computeLimitRegisters(pParse, string, iBreak);
        sqlite3VdbeAddOp2(file, OP_Rewind, context, iBreak);
        VdbeCoverage(file);
        prec = sqlite3GetTempReg(pParse);
        iStart = sqlite3VdbeAddOp2(file, OP_RowData, context, prec);
        sqlite3VdbeAddOp4Int(file, OP_NotFound, user, iCont, prec, 0);
        VdbeCoverage(file);
        sqlite3ReleaseTempReg(pParse, prec);
        selectInnerLoop(pParse, string, context, 0, 0, &sample_size, iCont,
                        iBreak);
        sqlite3VdbeResolveLabel(file, iCont);
        sqlite3VdbeAddOp2(file, OP_Next, context, iStart);
        VdbeCoverage(file);
        sqlite3VdbeResolveLabel(file, iBreak);
        sqlite3VdbeAddOp2(file, OP_Close, user, 0);
        sqlite3VdbeAddOp2(file, OP_Close, context, 0);
        break;
      }
    }
#ifndef SQLITE_OMIT_EXPLAIN if (0 == string->pNext) {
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
  if (string->selFlags & SF_UsesEphemeral) {
    int sg;            /* Loop counter */
    KeyInfo *pKeyInfo; /* Collating sequence for the result set */
    Select *pLoop;     /* For looping through SELECT statements */
    CollSeq **apColl;  /* For looping through pKeyInfo->aColl[] */
    int nCol;          /* Number of columns in result set */
    assert(0 == string->pNext);
    nCol = string->pEList->nExpr;
    pKeyInfo = sqlite3KeyInfoAlloc(exception, nCol, 1);
    if (!pKeyInfo) {
      parent = SQLITE_NOMEM_BKPT;
      goto multi_select_end;
    }
    sg = 0, apColl = pKeyInfo->aColl;
    while (nCol > sg) {
      *apColl = multiSelectCollSeq(pParse, string, sg);
      if (*apColl == 0) {
        *apColl = exception->pDfltColl;
      }
      sg++, apColl++;
    }
    pLoop = string;
    while (true) {
      pLoop = pLoop->pPrior
    }
    sqlite3KeyInfoUnref(pKeyInfo);
  }
multi_select_end:
  pDest->iSdst = sample_size.iSdst;
  pDest->nSdst = sample_size.nSdst;
  sqlite3SelectDelete(exception, pDelete);
  return parent;
}