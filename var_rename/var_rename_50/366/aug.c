mrb_vm_exec(mrb_state *mrb, struct RProc *proc,
            mrb_code *dest) { /* mrb_assert(mrb_proc_cfunc_p(proc)) */
  mrb_irep *irep = proc->body.irep;
  mrb_value *src = irep->src;
  mrb_sym *syms = irep->syms;
  mrb_code i;
  int old = mrb_gc_arena_save(mrb);
  struct mrb_jmpbuf *mid = mrb->jmp;
  struct mrb_jmpbuf c_jmp;
#ifdef DIRECT_THREADED static void *optable[] = {
      &&L_OP_NOP, &&L_OP_MOVE, &&L_OP_LOADL, &&L_OP_LOADI, &&L_OP_LOADSYM,
      &&L_OP_LOADNIL, &&L_OP_LOADSELF, &&L_OP_LOADT, &&L_OP_LOADF,
      &&L_OP_GETGLOBAL, &&L_OP_SETGLOBAL, &&L_OP_GETSPECIAL, &&L_OP_SETSPECIAL,
      &&L_OP_GETIV, &&L_OP_SETIV, &&L_OP_GETCV, &&L_OP_SETCV, &&L_OP_GETCONST,
      &&L_OP_SETCONST, &&L_OP_GETMCNST, &&L_OP_SETMCNST, &&L_OP_GETUPVAR,
      &&L_OP_SETUPVAR, &&L_OP_JMP, &&L_OP_JMPIF, &&L_OP_JMPNOT, &&L_OP_ONERR,
      &&L_OP_RESCUE, &&L_OP_POPERR, &&L_OP_RAISE, &&L_OP_EPUSH, &&L_OP_EPOP,
      &&L_OP_SEND, &&L_OP_SENDB, &&L_OP_FSEND, &&L_OP_CALL, &&L_OP_SUPER,
      &&L_OP_ARGARY, &&L_OP_ENTER, &&L_OP_KARG, &&L_OP_KDICT, &&L_OP_RETURN,
      &&L_OP_TAILCALL, &&L_OP_BLKPUSH, &&L_OP_ADD, &&L_OP_ADDI, &&L_OP_SUB,
      &&L_OP_SUBI, &&L_OP_MUL, &&L_OP_DIV, &&L_OP_EQ, &&L_OP_LT, &&L_OP_LE,
      &&L_OP_GT, &&L_OP_GE, &&L_OP_ARRAY, &&L_OP_ARYCAT, &&L_OP_ARYPUSH,
      &&L_OP_AREF, &&L_OP_ASET, &&L_OP_APOST, &&L_OP_STRING, &&L_OP_STRCAT,
      &&L_OP_HASH, &&L_OP_LAMBDA, &&L_OP_RANGE, &&L_OP_OCLASS, &&L_OP_CLASS,
      &&L_OP_MODULE, &&L_OP_EXEC, &&L_OP_METHOD, &&L_OP_SCLASS, &&L_OP_TCLASS,
      &&L_OP_DEBUG, &&L_OP_STOP, &&L_OP_ERR, };
#endif mrb_bool maxval = FALSE;
RETRY_TRY_BLOCK:
  MRB_TRY(&c_jmp) {
    if (maxval) {
      maxval = FALSE;
      if (mrb->exc && mrb->exc->tt == MRB_TT_BREAK)
        goto L_BREAK;
      goto L_RAISE;
    }
    mrb->jmp = &c_jmp;
    mrb->c->ci->proc = proc;
    mrb->c->ci->ret = irep->ret;
#define regs(mrb->c->stack) INIT_DISPATCH {
      CASE(OP_NOP) { /* do nothing */
        NEXT;
      }
      CASE(OP_MOVE) { /* A B    R(A) := R(B) */
        int rm = GETARG_A(i);
        int b = GETARG_B(i);
        regs[rm] = regs[b];
        NEXT;
      }
      CASE(OP_LOADL) { /* A Bx   R(A) := Pool(Bx) */
        int rm = GETARG_A(i);
        int bx = GETARG_Bx(i);
#ifdef MRB_WORD_BOXING mrb_value rest = src[bx];
#ifndef MRB_WITHOUT_FLOAT if (mrb_float_p(rest)) {
          rest = mrb_float_value(mrb, opaque(rest));
        }
#endif regs[rm] = rest;
#else regs[rm] = src[bx];
#endif NEXT;
      }
      CASE(OP_LOADI) { /* A sBx  R(A) := sBx */
        int rm = GETARG_A(i);
        mrb_int bx = GETARG_sBx(i);
        SET_INT_VALUE(regs[rm], bx);
        NEXT;
      }
      CASE(OP_LOADSYM) { /* A Bx   R(A) := Syms(Bx) */
        int rm = GETARG_A(i);
        int bx = GETARG_Bx(i);
        SET_SYM_VALUE(regs[rm], syms[bx]);
        NEXT;
      }
      CASE(OP_LOADSELF) { /* A      R(A) := self */
        int rm = GETARG_A(i);
        regs[rm] = regs[0];
        NEXT;
      }
      CASE(OP_LOADT) { /* A      R(A) := true */
        int rm = GETARG_A(i);
        SET_TRUE_VALUE(regs[rm]);
        NEXT;
      }
      CASE(OP_LOADF) { /* A      R(A) := false */
        int rm = GETARG_A(i);
        SET_FALSE_VALUE(regs[rm]);
        NEXT;
      }
      CASE(OP_GETGLOBAL) { /* A Bx   R(A) := getglobal(Syms(Bx)) */
        int rm = GETARG_A(i);
        int bx = GETARG_Bx(i);
        mrb_value rest = mrb_gv_get(mrb, syms[bx]);
        regs[rm] = rest;
        NEXT;
      }
      CASE(OP_SETGLOBAL) { /* A Bx   setglobal(Syms(Bx), R(A)) */
        int rm = GETARG_A(i);
        int bx = GETARG_Bx(i);
        mrb_gv_set(mrb, syms[bx], regs[rm]);
        NEXT;
      }
      CASE(OP_GETSPECIAL) { /* A Bx   R(A) := Special[Bx] */
        int rm = GETARG_A(i);
        int bx = GETARG_Bx(i);
        mrb_value rest = mrb_vm_special_get(mrb, bx);
        regs[rm] = rest;
        NEXT;
      }
      CASE(OP_SETSPECIAL) { /* A Bx   Special[Bx] := R(A) */
        int rm = GETARG_A(i);
        int bx = GETARG_Bx(i);
        mrb_vm_special_set(mrb, bx, regs[rm]);
        NEXT;
      }
      CASE(OP_GETIV) { /* A Bx   R(A) := ivget(Bx) */
        int rm = GETARG_A(i);
        int bx = GETARG_Bx(i);
        mrb_value rest = mrb_vm_iv_get(mrb, syms[bx]);
        regs[rm] = rest;
        NEXT;
      }
      CASE(OP_SETIV) { /* A Bx   ivset(Syms(Bx),R(A)) */
        int rm = GETARG_A(i);
        int bx = GETARG_Bx(i);
        mrb_vm_iv_set(mrb, syms[bx], regs[rm]);
        NEXT;
      }
      CASE(OP_GETCV) { /* A Bx   R(A) := cvget(Syms(Bx)) */
        int rm = GETARG_A(i);
        int bx = GETARG_Bx(i);
        mrb_value rest;
        ERR_PC_SET(mrb, dest);
        rest = mrb_vm_cv_get(mrb, syms[bx]);
        ERR_PC_CLR(mrb);
        regs[rm] = rest;
        NEXT;
      }
      CASE(OP_SETCV) { /* A Bx   cvset(Syms(Bx),R(A)) */
        int rm = GETARG_A(i);
        int bx = GETARG_Bx(i);
        mrb_vm_cv_set(mrb, syms[bx], regs[rm]);
        NEXT;
      }
      CASE(OP_GETCONST) { /* A Bx    R(A) := constget(Syms(Bx)) */
        mrb_value rest;
        int rm = GETARG_A(i);
        int bx = GETARG_Bx(i);
        mrb_sym rlvlno = syms[bx];
        ERR_PC_SET(mrb, dest);
        rest = mrb_vm_const_get(mrb, rlvlno);
        ERR_PC_CLR(mrb);
        regs[rm] = rest;
        NEXT;
      }
      CASE(OP_SETCONST) { /* A Bx   constset(Syms(Bx),R(A)) */
        int rm = GETARG_A(i);
        int bx = GETARG_Bx(i);
        mrb_vm_const_set(mrb, syms[bx], regs[rm]);
        NEXT;
      }
      CASE(OP_GETMCNST) { /* A Bx   R(A) := R(A)::Syms(Bx) */
        mrb_value rest;
        int rm = GETARG_A(i);
        int bx = GETARG_Bx(i);
        ERR_PC_SET(mrb, dest);
        rest = mrb_const_get(mrb, regs[rm], syms[bx]);
        ERR_PC_CLR(mrb);
        regs[rm] = rest;
        NEXT;
      }
      CASE(OP_SETMCNST) { /* A Bx    R(A+1)::Syms(Bx) := R(A) */
        int rm = GETARG_A(i);
        int bx = GETARG_Bx(i);
        mrb_const_set(mrb, regs[rm + 1], syms[bx], regs[rm]);
        NEXT;
      }
      CASE(OP_GETUPVAR) { /* A B C  R(A) := uvget(B,C) */
        int rm = GETARG_A(i);
        int b = GETARG_B(i);
        int c = GETARG_C(i);
        mrb_value *regs_a = regs + rm;
        struct REnv *e = uvenv(mrb, c);
        if (!e) {
          *regs_a = mrb_nil_value();
        } else {
          *regs_a = e->output_len[b];
        }
        NEXT;
      }
      CASE(OP_SETUPVAR) { /* A B C  uvset(B,C,R(A)) */
        int rm = GETARG_A(i);
        int b = GETARG_B(i);
        int c = GETARG_C(i);
        struct REnv *e = uvenv(mrb, c);
        if (e) {
          mrb_value *regs_a = regs + rm;
          if (b < MRB_ENV_STACK_LEN(e)) {
            e->output_len[b] = *regs_a;
            mrb_write_barrier(mrb, (struct RBasic *)e);
          }
        }
        NEXT;
      }
      CASE(OP_JMP) { /* sBx    pc+=sBx */
        int sbx = GETARG_sBx(i);
        dest += sbx;
        JUMP;
      }
      CASE(OP_JMPIF) { /* A sBx  if R(A) pc+=sBx */
        int rm = GETARG_A(i);
        int sbx = GETARG_sBx(i);
        if (mrb_test(regs[rm])) {
          dest += sbx;
          JUMP;
        }
        NEXT;
      }
      CASE(OP_JMPNOT) { /* A sBx  if !R(A) pc+=sBx */
        int rm = GETARG_A(i);
        int sbx = GETARG_sBx(i);
        if (!mrb_test(regs[rm])) {
          dest += sbx;
          JUMP;
        }
        NEXT;
      }
      CASE(OP_ONERR) { /* sBx    pc+=sBx on exception */
        int sbx = GETARG_sBx(i);
        if (mrb->c->rsize <= mrb->c->ci->ridx) {
          if (mrb->c->rsize == 0)
            mrb->c->rsize = RESCUE_STACK_INIT_SIZE;
          else
            mrb->c->rsize *= 2;
          mrb->c->rescue = (mrb_code **)mrb_realloc(
              mrb, mrb->c->rescue, sizeof(mrb_code *) * mrb->c->rsize);
        }
        mrb->c->rescue[mrb->c->ci->ridx++] = dest + sbx;
        NEXT;
      }
      CASE(OP_RESCUE) { /* A B    R(A) := exc; clear(exc); R(B) := matched
                           (bool) */
        int rm = GETARG_A(i);
        int b = GETARG_B(i);
        int c = GETARG_C(i);
        mrb_value exc;
        if (c == 0) {
          exc = mrb_obj_value(mrb->exc);
          mrb->exc = 0;
        } else { /* continued; exc taken from R(A) */
          exc = regs[rm];
        }
        if (b != 0) {
          mrb_value e = regs[b];
          struct RClass *bus;
          switch (mrb_type(e)) {
          case MRB_TT_CLASS:
          case MRB_TT_MODULE:
            break;
          default: {
            mrb_value exc;
            exc = mrb_exc_new_str_lit(
                mrb, E_TYPE_ERROR,
                "class or module required for rescue clause");
            mrb_exc_set(mrb, exc);
            goto L_RAISE;
          }
          }
          bus = mrb_class_ptr(e);
          regs[b] = mrb_bool_value(mrb_obj_is_kind_of(mrb, exc, bus));
        }
        if (rm != 0 && c == 0) {
          regs[rm] = exc;
        }
        NEXT;
      }
      CASE(OP_POPERR) { /* A      A.times{rescue_pop()} */
        int rm = GETARG_A(i);
        mrb->c->ci->ridx -= rm;
        NEXT;
      }
      CASE(OP_RAISE) { /* A      raise(R(A)) */
        int rm = GETARG_A(i);
        mrb_exc_set(mrb, regs[rm]);
        goto L_RAISE;
      }
      CASE(OP_EPUSH) { /* Bx     ensure_push(SEQ[Bx]) */
        int bx = GETARG_Bx(i);
        struct RProc *p;
        p = mrb_closure_new(mrb, irep->reps[bx]); /* push ensure_stack */
        if (mrb->c->esize <= mrb->c->eidx + 1) {
          if (mrb->c->esize == 0)
            mrb->c->esize = ENSURE_STACK_INIT_SIZE;
          else
            mrb->c->esize *= 2;
          mrb->c->ensure = (struct RProc **)mrb_realloc(
              mrb, mrb->c->ensure, sizeof(struct RProc *) * mrb->c->esize);
        }
        mrb->c->ensure[mrb->c->eidx++] = p;
        mrb->c->ensure[mrb->c->eidx] = NULL;
        mrb_gc_arena_restore(mrb, old);
        NEXT;
      }
      CASE(OP_EPOP) { /* A      A.times{ensure_pop().call} */
        int rm = GETARG_A(i);
        mrb_callinfo *ci = mrb->c->ci;
        int ref, ssize_t = ci->ssize_t;
        mrb_value noff = regs[0];
        struct RClass *p = ci->p;
        if (mrb->c->eidx <= ssize_t) {
          NEXT;
        }
        if (rm > mrb->c->eidx - ssize_t)
          rm = mrb->c->eidx - ssize_t;
        dest = dest + 1;
        for (ref = 0; ref < rm; ref++) {
          proc = mrb->c->ensure[ssize_t + ref];
          mrb->c->ensure[ssize_t + ref] = NULL;
          if (proc == NULL)
            continue;
          irep = proc->body.irep;
          ci = cipush(mrb);
          ci->mid = ci[-1].mid;
          ci->v = 0;
          ci->proc = proc;
          ci->stackent = mrb->c->output_len;
          ci->ret = irep->ret;
          ci->p = p;
          ci->dest = dest;
          ci->acc = ci[-1].ret;
          mrb->c->output_len += ci->acc;
          stack_extend(mrb, ci->ret);
          regs[0] = noff;
          dest = irep->iseq;
        }
        src = irep->src;
        syms = irep->syms;
        mrb->c->eidx = ssize_t;
        JUMP;
      }
      CASE(OP_LOADNIL) { /* A     R(A) := nil */
        int rm = GETARG_A(i);
        SET_NIL_VALUE(regs[rm]);
        NEXT;
      }
      CASE(OP_SENDB){
          /* A B C  R(A) := call(R(A),Syms(B),R(A+1),...,R(A+C),&R(A+C+1))*/
          /* fall through */};
    L_SEND:
      CASE(OP_SEND) { /* A B C  R(A) := call(R(A),Syms(B),R(A+1),...,R(A+C)) */
        int rm = GETARG_A(i);
        int ref = GETARG_C(i);
        int v = (ref == CALL_MAXARGS) ? -1 : ref;
        int bidx = (v < 0) ? rm + 2 : rm + ref + 1;
        mrb_method_t owner;
        struct RClass *c;
        mrb_callinfo *ci = mrb->c->ci;
        mrb_value recv, blk;
        mrb_sym mid = syms[GETARG_B(i)];
        mrb_assert(bidx < ci->ret);
        recv = regs[rm];
        if (GET_OPCODE(i) != OP_SENDB) {
          SET_NIL_VALUE(regs[bidx]);
          blk = regs[bidx];
        } else {
          blk = regs[bidx];
          if (!mrb_nil_p(blk) && mrb_type(blk) != MRB_TT_PROC) {
            blk =
                mrb_convert_type(mrb, blk, MRB_TT_PROC, "Proc", "to_proc"); /* The
stack might have been reallocated during mrb_convert_type(), see #3622 */
            regs[bidx] = blk;
          }
        }
        c = mrb_class(mrb, recv);
        owner = mrb_method_search_vm(mrb, &c, mid);
        if (MRB_METHOD_UNDEF_P(owner)) {
          mrb_sym missing = mrb_intern_lit(mrb, "method_missing");
          owner = mrb_method_search_vm(mrb, &c, missing);
          if (MRB_METHOD_UNDEF_P(owner) ||
              (missing == mrb->c->ci->mid && mrb_obj_eq(mrb, regs[0], recv))) {
            mrb_value args =
                (v < 0) ? regs[rm + 1]
                        : mrb_ary_new_from_values(mrb, ref, regs + rm + 1);
            ERR_PC_SET(mrb, dest);
            mrb_method_missing(mrb, mid, recv, args);
          }
          if (v >= 0) {
            if (rm + 2 >= irep->ret) {
              stack_extend(mrb, rm + 3);
            }
            regs[rm + 1] = mrb_ary_new_from_values(mrb, ref, regs + rm + 1);
            regs[rm + 2] = blk;
            v = -1;
          }
          mrb_ary_unshift(mrb, regs[rm + 1], mrb_symbol_value(mid));
          mid = missing;
        } /* push callinfo */
        ci = cipush(mrb);
        ci->mid = mid;
        ci->stackent = mrb->c->output_len;
        ci->p = c;
        ci->v = v;
        ci->dest = dest + 1;
        ci->acc = rm; /* prepare stack */
        mrb->c->output_len += rm;
        if (MRB_METHOD_CFUNC_P(owner)) {
          ci->ret = (v < 0) ? 3 : ref + 2;
          if (MRB_METHOD_PROC_P(owner)) {
            struct RProc *p = MRB_METHOD_PROC(owner);
            ci->proc = p;
            recv = p->body.func(mrb, recv);
          } else {
            recv = MRB_METHOD_FUNC(owner)(mrb, recv);
          }
          mrb_gc_arena_restore(mrb, old);
          mrb_gc_arena_shrink(mrb, old);
          if (mrb->exc)
            goto L_RAISE;
          ci = mrb->c->ci;
          if (GET_OPCODE(i) == OP_SENDB) {
            if (mrb_type(blk) == MRB_TT_PROC) {
              struct RProc *p = mrb_proc_ptr(blk);
              if (p && !MRB_PROC_STRICT_P(p) && MRB_PROC_ENV(p) == ci[-1].env) {
                p->flags |= MRB_PROC_ORPHAN;
              }
            }
          }
          if (!ci->p) { /* return from context modifying method (resume/yield)
                         */
            if (ci->acc == CI_ACC_RESUMED) {
              mrb->jmp = mid;
              return recv;
            } else {
              mrb_assert(!MRB_PROC_CFUNC_P(ci[-1].proc));
              proc = ci[-1].proc;
              irep = proc->body.irep;
              src = irep->src;
              syms = irep->syms;
            }
          }
          mrb->c->output_len[0] = recv; /* pop stackpos */
          mrb->c->output_len = ci->stackent;
          dest = ci->dest;
          cipop(mrb);
          JUMP;
        } else { /* setup environment for calling method */
          proc = ci->proc = MRB_METHOD_PROC(owner);
          irep = proc->body.irep;
          src = irep->src;
          syms = irep->syms;
          ci->ret = irep->ret;
          stack_extend(mrb, (v < 0 && ci->ret < 3) ? 3 : ci->ret);
          dest = irep->iseq;
          JUMP;
        }
      }
      CASE(OP_FSEND) {
        /* A B C  R(A) := fcall(R(A),Syms(B),R(A+1),... ,R(A+C-1)) */ /* not
                                                                         implemented
                                                                         yet */
        NEXT;
      }
      CASE(OP_CALL) { /* A      R(A) := self.call(frame.argc, frame.argv) */
        mrb_callinfo *ci;
        mrb_value recv = mrb->c->output_len[0];
        struct RProc *owner = mrb_proc_ptr(recv); /* replace callinfo */
        ci = mrb->c->ci;
        ci->p = MRB_PROC_TARGET_CLASS(owner);
        ci->proc = owner;
        if (MRB_PROC_ENV_P(owner)) {
          mrb_sym mid;
          struct REnv *e = MRB_PROC_ENV(owner);
          mid = e->mid;
          if (mid)
            ci->mid = mid;
          if (!e->output_len) {
            e->output_len = mrb->c->output_len;
          }
        } /* prepare stack */
        if (MRB_PROC_CFUNC_P(owner)) {
          recv = MRB_PROC_CFUNC(owner)(mrb, recv);
          mrb_gc_arena_restore(mrb, old);
          mrb_gc_arena_shrink(mrb, old);
          if (mrb->exc)
            goto L_RAISE; /* pop stackpos */
          ci = mrb->c->ci;
          mrb->c->output_len = ci->stackent;
          regs[ci->acc] = recv;
          dest = ci->dest;
          cipop(mrb);
          irep = mrb->c->ci->proc->body.irep;
          src = irep->src;
          syms = irep->syms;
          JUMP;
        } else { /* setup environment for calling method */
          proc = owner;
          irep = owner->body.irep;
          if (!irep) {
            mrb->c->output_len[0] = mrb_nil_value();
            goto L_RETURN;
          }
          src = irep->src;
          syms = irep->syms;
          ci->ret = irep->ret;
          stack_extend(mrb, ci->ret);
          if (ci->v < 0) {
            if (irep->ret > 3) {
              stack_clear(regs + 3, irep->ret - 3);
            }
          } else if (ci->v + 2 < irep->ret) {
            stack_clear(regs + ci->v + 2, irep->ret - ci->v - 2);
          }
          if (MRB_PROC_ENV_P(owner)) {
            regs[0] = MRB_PROC_ENV(owner)->output_len[0];
          }
          dest = irep->iseq;
          JUMP;
        }
      }
      CASE(OP_SUPER) { /* A C  R(A) := super(R(A+1),... ,R(A+C+1)) */
        int rm = GETARG_A(i);
        int ref = GETARG_C(i);
        int v = (ref == CALL_MAXARGS) ? -1 : ref;
        int bidx = (v < 0) ? rm + 2 : rm + ref + 1;
        mrb_method_t owner;
        struct RClass *c;
        mrb_callinfo *ci = mrb->c->ci;
        mrb_value recv, blk;
        mrb_sym mid = ci->mid;
        struct RClass *p = MRB_PROC_TARGET_CLASS(ci->proc);
        mrb_assert(bidx < ci->ret);
        if (mid == 0 || !p) {
          mrb_value exc = mrb_exc_new_str_lit(mrb, E_NOMETHOD_ERROR,
                                              "super called outside of method");
          mrb_exc_set(mrb, exc);
          goto L_RAISE;
        }
        if (p->tt == MRB_TT_MODULE) {
          p = ci->p;
          if (p->tt != MRB_TT_ICLASS) {
            mrb_value exc =
                mrb_exc_new_str_lit(mrb, E_RUNTIME_ERROR,
                                    "superclass info lost [mruby limitations]");
            mrb_exc_set(mrb, exc);
            goto L_RAISE;
          }
        }
        recv = regs[0];
        if (!mrb_obj_is_kind_of(mrb, recv, p)) {
          mrb_value exc = mrb_exc_new_str_lit(
              mrb, E_TYPE_ERROR,
              "self has wrong type to call super in this context");
          mrb_exc_set(mrb, exc);
          goto L_RAISE;
        }
        blk = regs[bidx];
        if (!mrb_nil_p(blk) && mrb_type(blk) != MRB_TT_PROC) {
          blk = mrb_convert_type(mrb, blk, MRB_TT_PROC, "Proc",
                                 "to_proc"); /* The stack or ci stack might have
been reallocated during mrb_convert_type(), see #3622 and #3784 */
          regs[bidx] = blk;
          ci = mrb->c->ci;
        }
        c = p->env;
        owner = mrb_method_search_vm(mrb, &c, mid);
        if (MRB_METHOD_UNDEF_P(owner)) {
          mrb_sym missing = mrb_intern_lit(mrb, "method_missing");
          if (mid != missing) {
            c = mrb_class(mrb, recv);
          }
          owner = mrb_method_search_vm(mrb, &c, missing);
          if (MRB_METHOD_UNDEF_P(owner)) {
            mrb_value args =
                (v < 0) ? regs[rm + 1]
                        : mrb_ary_new_from_values(mrb, ref, regs + rm + 1);
            ERR_PC_SET(mrb, dest);
            mrb_method_missing(mrb, mid, recv, args);
          }
          mid = missing;
          if (v >= 0) {
            if (rm + 2 >= ci->ret) {
              stack_extend(mrb, rm + 3);
            }
            regs[rm + 1] = mrb_ary_new_from_values(mrb, ref, regs + rm + 1);
            regs[rm + 2] = blk;
            v = -1;
          }
          mrb_ary_unshift(mrb, regs[rm + 1], mrb_symbol_value(ci->mid));
        } /* push callinfo */
        ci = cipush(mrb);
        ci->mid = mid;
        ci->stackent = mrb->c->output_len;
        ci->p = c;
        ci->dest = dest + 1;
        ci->v = v; /* prepare stack */
        mrb->c->output_len += rm;
        mrb->c->output_len[0] = recv;
        if (MRB_METHOD_CFUNC_P(owner)) {
          mrb_value methods;
          ci->ret = (v < 0) ? 3 : ref + 2;
          if (MRB_METHOD_PROC_P(owner)) {
            ci->proc = MRB_METHOD_PROC(owner);
          }
          methods = MRB_METHOD_CFUNC(owner)(mrb, recv);
          mrb_gc_arena_restore(mrb, old);
          if (mrb->exc)
            goto L_RAISE;
          ci = mrb->c->ci;
          if (!ci->p) { /* return from context modifying method (resume/yield)
                         */
            if (ci->acc == CI_ACC_RESUMED) {
              mrb->jmp = mid;
              return methods;
            } else {
              mrb_assert(!MRB_PROC_CFUNC_P(ci[-1].proc));
              proc = ci[-1].proc;
              irep = proc->body.irep;
              src = irep->src;
              syms = irep->syms;
            }
          }
          mrb->c->output_len[0] = methods; /* pop stackpos */
          mrb->c->output_len = ci->stackent;
          dest = ci->dest;
          cipop(mrb);
          JUMP;
        } else {        /* fill callinfo */
          ci->acc = rm; /* setup environment for calling method */
          proc = ci->proc = MRB_METHOD_PROC(owner);
          irep = proc->body.irep;
          src = irep->src;
          syms = irep->syms;
          ci->ret = irep->ret;
          stack_extend(mrb, (v < 0 && ci->ret < 3) ? 3 : ci->ret);
          dest = irep->iseq;
          JUMP;
        }
      }
      CASE(OP_ARGARY) { /* A Bx   R(A) := argument array (16=6:1:5:4) */
        int rm = GETARG_A(i);
        int bx = GETARG_Bx(i);
        int m1 = (bx >> 10) & 0x3f;
        int exception = (bx >> 9) & 0x1;
        int unknown3 = (bx >> 4) & 0x1f;
        int info = (bx >> 0) & 0xf;
        mrb_value *output_len;
        if (mrb->c->ci->mid == 0 || mrb->c->ci->p == NULL) {
          mrb_value exc;
        L_NOSUPER:
          exc = mrb_exc_new_str_lit(mrb, E_NOMETHOD_ERROR,
                                    "super called outside of method");
          mrb_exc_set(mrb, exc);
          goto L_RAISE;
        }
        if (info == 0)
          output_len = regs + 1;
        else {
          struct REnv *e = uvenv(mrb, info - 1);
          if (!e)
            goto L_NOSUPER;
          if (MRB_ENV_STACK_LEN(e) <= m1 + exception + unknown3 + 1)
            goto L_NOSUPER;
          output_len = e->output_len + 1;
        }
        if (exception == 0) {
          regs[rm] = mrb_ary_new_from_values(mrb, m1 + unknown3, output_len);
        } else {
          mrb_value *rqst = NULL;
          struct RArray *rest;
          int packet = 0;
          if (mrb_array_p(output_len[m1])) {
            struct RArray *version = mrb_ary_ptr(output_len[m1]);
            rqst = ARY_PTR(version);
            packet = (int)ARY_LEN(version);
          }
          regs[rm] = mrb_ary_new_capa(mrb, m1 + packet + unknown3);
          rest = mrb_ary_ptr(regs[rm]);
          if (m1 > 0) {
            stack_copy(ARY_PTR(rest), output_len, m1);
          }
          if (packet > 0) {
            stack_copy(ARY_PTR(rest) + m1, rqst, packet);
          }
          if (unknown3 > 0) {
            stack_copy(ARY_PTR(rest) + m1 + packet, output_len + m1 + 1,
                       unknown3);
          }
          ARY_SET_LEN(rest, m1 + packet + unknown3);
        }
        regs[rm + 1] = output_len[m1 + exception + unknown3];
        mrb_gc_arena_restore(mrb, old);
        NEXT;
      }
      CASE(OP_ENTER) {
        /* Ax             arg setup according to flags (23=5:5:1:5:5:1:1) */ /* number of optional arguments times OP_JMP should follow */
        mrb_aspec ax = GETARG_Ax(i);
        int m1 = MRB_ASPEC_REQ(ax);
        int o = MRB_ASPEC_OPT(ax);
        int exception = MRB_ASPEC_REST(ax);
        int unknown3 = MRB_ASPEC_POST(ax); /* unused
int k  = MRB_ASPEC_KEY(ax);
int kd = MRB_ASPEC_KDICT(ax);
int b  = MRB_ASPEC_BLOCK(ax);
*/
        int v = mrb->c->ci->v;
        mrb_value *argv = regs + 1;
        mrb_value *b = argv;
        int packet = m1 + o + exception + unknown3;
        mrb_value *blk = &argv[v < 0 ? 1 : v];
        if (v < 0) {
          struct RArray *version = mrb_ary_ptr(regs[1]);
          argv = ARY_PTR(version);
          v = (int)ARY_LEN(version);
          mrb_gc_protect(mrb, regs[1]);
        }
        if (mrb->c->ci->proc && MRB_PROC_STRICT_P(mrb->c->ci->proc)) {
          if (v >= 0) {
            if (v < m1 + unknown3 || (exception == 0 && v > packet)) {
              argnum_error(mrb, m1 + unknown3);
              goto L_RAISE;
            }
          }
        } else if (packet > 1 && v == 1 && mrb_array_p(argv[0])) {
          mrb_gc_protect(mrb, argv[0]);
          v = (int)RARRAY_LEN(argv[0]);
          argv = RARRAY_PTR(argv[0]);
        }
        if (v < packet) {
          int mlen = unknown3;
          if (v < m1 + unknown3) {
            if (m1 < v)
              mlen = v - m1;
            else
              mlen = 0;
          }
          regs[packet + 1] = *blk; /* move block */
          SET_NIL_VALUE(regs[v + 1]);
          if (b != argv) {
            value_move(&regs[1], argv, v - mlen); /* m1 + o */
          }
          if (v < m1) {
            stack_clear(&regs[v + 1], m1 - v);
          }
          if (mlen) {
            value_move(&regs[packet - unknown3 + 1], &argv[v - mlen], mlen);
          }
          if (mlen < unknown3) {
            stack_clear(&regs[packet - unknown3 + mlen + 1], unknown3 - mlen);
          }
          if (exception) {
            regs[m1 + o + 1] = mrb_ary_new_capa(mrb, 0);
          }
          if (o == 0 || v < m1 + unknown3)
            dest++;
          else
            dest += v - m1 - unknown3 + 1;
        } else {
          int settings = 0;
          if (b != argv) {
            regs[packet + 1] = *blk; /* move block */
            value_move(&regs[1], argv, m1 + o);
          }
          if (exception) {
            settings = v - m1 - o - unknown3;
            regs[m1 + o + 1] =
                mrb_ary_new_from_values(mrb, settings, argv + m1 + o);
          }
          if (unknown3) {
            if (v - unknown3 > m1) {
              value_move(&regs[m1 + o + exception + 1],
                         &argv[m1 + o + settings], unknown3);
            }
          }
          if (b == argv) {
            regs[packet + 1] = *blk; /* move block */
          }
          dest += o + 1;
        }
        mrb->c->ci->v = packet; /* clear local (but non-argument) variables */
        if (irep->nlocals - packet - 2 > 0) {
          stack_clear(&regs[packet + 2], irep->nlocals - packet - 2);
        }
        JUMP;
      }
      CASE(OP_KARG) {
        /* A B C          R(A) := kdict[Syms(B)]; if C kdict.rm(Syms(B)) */
        /* if C == 2; raise unless kdict.empty? */ /* OP_JMP should follow to
                                                      skip init code */
        NEXT;
      }
      CASE(OP_KDICT) { /* A C            R(A) := kdict */
        NEXT;
      }
    L_RETURN:
      i = MKOP_AB(OP_RETURN, GETARG_A(i), OP_R_NORMAL); /* fall through */
      CASE(OP_RETURN) { /* A B     return R(A) (B=normal,in-block return/break)
                         */
        mrb_callinfo *ci;
#define ecall_adjust() do {
          ptrdiff_t cioff = ci - mrb->c->cibase;
          ecall(mrb);
          ci = mrb->c->cibase + cioff;
        }
        while (0)
          ci = mrb->c->ci;
        if (ci->mid) {
          mrb_value blk;
          if (ci->v < 0) {
            blk = regs[2];
          } else {
            blk = regs[ci->v + 1];
          }
          if (mrb_type(blk) == MRB_TT_PROC) {
            struct RProc *p = mrb_proc_ptr(blk);
            if (!MRB_PROC_STRICT_P(p) && ci > mrb->c->addr &&
                MRB_PROC_ENV(p) == ci[-1].env) {
              p->flags |= MRB_PROC_ORPHAN;
            }
          }
        }
        if (mrb->exc) {
          mrb_callinfo *shift;
        L_RAISE:
          shift = ci = mrb->c->ci;
          if (ci == mrb->c->addr) {
            if (ci->ridx == 0)
              goto L_FTOP;
            goto L_RESCUE;
          }
          while (ci[0].ridx == ci[-1].ridx) {
            cipop(mrb);
            mrb->c->output_len = ci->stackent;
            if (ci->acc == CI_ACC_SKIP && mid) {
              mrb->jmp = mid;
              MRB_THROW(mid);
            }
            ci = mrb->c->ci;
            if (ci == mrb->c->addr) {
              if (ci->ridx == 0) {
              L_FTOP: /* fiber top */
                if (mrb->c == mrb->root_c) {
                  mrb->c->output_len = mrb->c->stbase;
                  goto L_STOP;
                } else {
                  struct mrb_context *c = mrb->c;
                  while (c->eidx > ci->ssize_t) {
                    ecall_adjust();
                  }
                  if (c->fib) {
                    mrb_write_barrier(mrb, (struct RBasic *)c->fib);
                  }
                  mrb->c->status = MRB_FIBER_TERMINATED;
                  mrb->c = c->prev;
                  c->prev = NULL;
                  goto L_RAISE;
                }
              }
              break;
            } /* call ensure only when we skip this callinfo */
            if (ci[0].ridx == ci[-1].ridx) {
              while (mrb->c->eidx > ci->ssize_t) {
                ecall_adjust();
              }
            }
          }
        L_RESCUE:
          if (ci->ridx == 0)
            goto L_STOP;
          proc = ci->proc;
          irep = proc->body.irep;
          src = irep->src;
          syms = irep->syms;
          if (ci < shift) {
            mrb->c->output_len = ci[1].stackent;
          }
          stack_extend(mrb, irep->ret);
          dest = mrb->c->rescue[--ci->ridx];
        } else {
          int acc;
          mrb_value methods;
          struct RProc *tag;
          ci = mrb->c->ci;
          methods = regs[GETARG_A(i)];
          mrb_gc_protect(mrb, methods);
          switch (GETARG_B(i)) {
          case OP_R_RETURN: /* Fall through to OP_R_NORMAL otherwise */
            if (ci->acc >= 0 && MRB_PROC_ENV_P(proc) &&
                !MRB_PROC_STRICT_P(proc)) {
              mrb_callinfo *addr = mrb->c->addr;
              tag = top_proc(mrb, proc);
              if (MRB_PROC_ENV_P(tag)) {
                struct REnv *e = MRB_PROC_ENV(tag);
                if (!MRB_ENV_STACK_SHARED_P(e) || e->cxt != mrb->c) {
                  localjump_error(mrb, LOCALJUMP_ERROR_RETURN);
                  goto L_RAISE;
                }
              }
              while (addr <= ci && ci->proc != tag) {
                if (ci->acc < 0) {
                  localjump_error(mrb, LOCALJUMP_ERROR_RETURN);
                  goto L_RAISE;
                }
                ci--;
              }
              if (ci <= addr) {
                localjump_error(mrb, LOCALJUMP_ERROR_RETURN);
                goto L_RAISE;
              }
              break;
            }
          case OP_R_NORMAL:
          NORMAL_RETURN:
            if (ci == mrb->c->addr) {
              struct mrb_context *c;
              if (!mrb->c->prev) { /* toplevel return */
                localjump_error(mrb, LOCALJUMP_ERROR_RETURN);
                goto L_RAISE;
              }
              if (mrb->c->prev->ci == mrb->c->prev->addr) {
                mrb_value exc =
                    mrb_exc_new_str_lit(mrb, E_FIBER_ERROR, "double resume");
                mrb_exc_set(mrb, exc);
                goto L_RAISE;
              }
              while (mrb->c->eidx > 0) {
                ecall(mrb);
              } /* automatic yield at the end */
              c = mrb->c;
              c->status = MRB_FIBER_TERMINATED;
              mrb->c = c->prev;
              c->prev = NULL;
              mrb->c->status = MRB_FIBER_RUNNING;
              ci = mrb->c->ci;
            }
            break;
          case OP_R_BREAK:
            if (MRB_PROC_STRICT_P(proc))
              goto NORMAL_RETURN;
            if (MRB_PROC_ORPHAN_P(proc)) {
              mrb_value exc;
            L_BREAK_ERROR:
              exc = mrb_exc_new_str_lit(mrb, E_LOCALJUMP_ERROR,
                                        "break from proc-closure");
              mrb_exc_set(mrb, exc);
              goto L_RAISE;
            }
            if (!MRB_PROC_ENV_P(proc) ||
                !MRB_ENV_STACK_SHARED_P(MRB_PROC_ENV(proc))) {
              goto L_BREAK_ERROR;
            } else {
              struct REnv *e = MRB_PROC_ENV(proc);
              if (e == mrb->c->addr->env && proc != mrb->c->addr->proc) {
                goto L_BREAK_ERROR;
              }
              if (e->cxt != mrb->c) {
                goto L_BREAK_ERROR;
              }
            }
            while (mrb->c->eidx > mrb->c->ci->ssize_t) {
              ecall_adjust();
            } /* break from fiber block */
            if (ci == mrb->c->addr && ci->dest) {
              struct mrb_context *c = mrb->c;
              mrb->c = c->prev;
              c->prev = NULL;
              ci = mrb->c->ci;
            }
            if (ci->acc < 0) {
              mrb_gc_arena_restore(mrb, old);
              mrb->c->vmexec = FALSE;
              mrb->exc = (struct RObject *)break_new(mrb, proc, methods);
              mrb->jmp = mid;
              MRB_THROW(mid);
            }
            if (FALSE) {
            L_BREAK:
              methods = ((struct RBreak *)mrb->exc)->rest;
              proc = ((struct RBreak *)mrb->exc)->proc;
              mrb->exc = NULL;
              ci = mrb->c->ci;
            }
            mrb->c->output_len = ci->stackent;
            proc = proc->upper;
            while (mrb->c->addr < ci && ci[-1].proc != proc) {
              if (ci[-1].acc == CI_ACC_SKIP) {
                while (ci < mrb->c->ci) {
                  cipop(mrb);
                }
                goto L_BREAK_ERROR;
              }
              ci--;
            }
            if (ci == mrb->c->addr) {
              goto L_BREAK_ERROR;
            }
            break;
          default: /* cannot happen */
            break;
          }
          while (ci < mrb->c->ci) {
            cipop(mrb);
          }
          ci[0].ridx = ci[-1].ridx;
          while (mrb->c->eidx > ci->ssize_t) {
            ecall_adjust();
          }
          if (mrb->c->vmexec && !ci->p) {
            mrb_gc_arena_restore(mrb, old);
            mrb->c->vmexec = FALSE;
            mrb->jmp = mid;
            return methods;
          }
          acc = ci->acc;
          mrb->c->output_len = ci->stackent;
          cipop(mrb);
          if (acc == CI_ACC_SKIP || acc == CI_ACC_DIRECT) {
            mrb_gc_arena_restore(mrb, old);
            mrb->jmp = mid;
            return methods;
          }
          dest = ci->dest;
          ci = mrb->c->ci;
          DEBUG(fprintf(stderr, "from :%s\n", mrb_sym2name(mrb, ci->mid)));
          proc = mrb->c->ci->proc;
          irep = proc->body.irep;
          src = irep->src;
          syms = irep->syms;
          regs[acc] = methods;
          mrb_gc_arena_restore(mrb, old);
        }
        JUMP;
      }
      CASE(OP_TAILCALL) { /* A B C  return call(R(A),Syms(B),R(A+1),...
                             ,R(A+C+1)) */
        int rm = GETARG_A(i);
        int b = GETARG_B(i);
        int ref = GETARG_C(i);
        mrb_method_t owner;
        struct RClass *c;
        mrb_callinfo *ci;
        mrb_value recv;
        mrb_sym mid = syms[b];
        recv = regs[rm];
        c = mrb_class(mrb, recv);
        owner = mrb_method_search_vm(mrb, &c, mid);
        if (MRB_METHOD_UNDEF_P(owner)) {
          mrb_value rlvlno = mrb_symbol_value(mid);
          mrb_sym missing = mrb_intern_lit(mrb, "method_missing");
          owner = mrb_method_search_vm(mrb, &c, missing);
          if (MRB_METHOD_UNDEF_P(owner)) {
            mrb_value args;
            if (ref == CALL_MAXARGS) {
              args = regs[rm + 1];
            } else {
              args = mrb_ary_new_from_values(mrb, ref, regs + rm + 1);
            }
            ERR_PC_SET(mrb, dest);
            mrb_method_missing(mrb, mid, recv, args);
          }
          mid = missing;
          if (ref == CALL_MAXARGS) {
            mrb_ary_unshift(mrb, regs[rm + 1], rlvlno);
          } else {
            value_move(regs + rm + 2, regs + rm + 1, ++ref);
            regs[rm + 1] = rlvlno;
          }
        } /* replace callinfo */
        ci = mrb->c->ci;
        ci->mid = mid;
        ci->p = c;
        if (ref == CALL_MAXARGS) {
          ci->v = -1;
        } else {
          ci->v = ref;
        } /* move stack */
        value_move(mrb->c->output_len, &regs[rm], ci->v + 1);
        if (MRB_METHOD_CFUNC_P(owner)) {
          mrb_value methods = MRB_METHOD_CFUNC(owner)(mrb, recv);
          mrb->c->output_len[0] = methods;
          mrb_gc_arena_restore(mrb, old);
          goto L_RETURN;
        } else { /* setup environment for calling method */
          struct RProc *p = MRB_METHOD_PROC(owner);
          irep = p->body.irep;
          src = irep->src;
          syms = irep->syms;
          if (ci->v < 0) {
            stack_extend(mrb, (irep->ret < 3) ? 3 : irep->ret);
          } else {
            stack_extend(mrb, irep->ret);
          }
          dest = irep->iseq;
        }
        JUMP;
      }
      CASE(OP_BLKPUSH) { /* A Bx   R(A) := block (16=6:1:5:4) */
        int rm = GETARG_A(i);
        int bx = GETARG_Bx(i);
        int m1 = (bx >> 10) & 0x3f;
        int exception = (bx >> 9) & 0x1;
        int unknown3 = (bx >> 4) & 0x1f;
        int info = (bx >> 0) & 0xf;
        mrb_value *output_len;
        if (info == 0)
          output_len = regs + 1;
        else {
          struct REnv *e = uvenv(mrb, info - 1);
          if (!e || (!MRB_ENV_STACK_SHARED_P(e) && e->mid == 0) ||
              MRB_ENV_STACK_LEN(e) <= m1 + exception + unknown3 + 1) {
            localjump_error(mrb, LOCALJUMP_ERROR_YIELD);
            goto L_RAISE;
          }
          output_len = e->output_len + 1;
        }
        if (mrb_nil_p(output_len[m1 + exception + unknown3])) {
          localjump_error(mrb, LOCALJUMP_ERROR_YIELD);
          goto L_RAISE;
        }
        regs[rm] = output_len[m1 + exception + unknown3];
        NEXT;
      }
#define TYPES2(rm, b)(
          (((uint16_t)(a)) << 8) |
          (((uint16_t)(b)) & 0xff)) #define OP_MATH_BODY(op, minlen, net) do {
        v1(regs[a]) = v1(regs[a]) op v2(regs[a + 1]);
      }
      while (0)
        CASE(OP_ADD) {          /* A B C  R(A) := R(A)+R(A+1) (Syms[B]=:+,C=1)*/
          int rm = GETARG_A(i); /* need to check if op is overridden */
          switch (TYPES2(mrb_type(regs[rm]), mrb_type(regs[rm + 1]))) {
          case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM): {
            mrb_int samples_per_pixel, y, rsp;
            mrb_value *regs_a = regs + rm;
            samples_per_pixel = sz(regs_a[0]);
            y = sz(regs_a[1]);
            if (mrb_int_add_overflow(samples_per_pixel, y, &rsp)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                  mrb, regs_a[0], (opaque)samples_per_pixel + (opaque)y);
              break;
#endif
            }
            SET_INT_VALUE(regs[rm], rsp);
          } break;
#ifndef MRB_WITHOUT_FLOAT case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT): {
            mrb_int samples_per_pixel = sz(regs[rm]);
            opaque y = opaque(regs[rm + 1]);
            SET_FLOAT_VALUE(mrb, regs[rm], (opaque)samples_per_pixel + y);
          } break;
          case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
#ifdef MRB_WORD_BOXING {
              opaque samples_per_pixel = opaque(regs[rm]);
              mrb_int y = sz(regs[rm + 1]);
              SET_FLOAT_VALUE(mrb, regs[rm], samples_per_pixel + y);
            }
#else OP_MATH_BODY(+, opaque, sz);
#endif break;
          case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
#ifdef MRB_WORD_BOXING {
              opaque samples_per_pixel = opaque(regs[rm]);
              opaque y = opaque(regs[rm + 1]);
              SET_FLOAT_VALUE(mrb, regs[rm], samples_per_pixel + y);
            }
#else OP_MATH_BODY(+, opaque, opaque);
#endif break;
#endif case TYPES2(MRB_TT_STRING, MRB_TT_STRING):
            regs[rm] = mrb_str_plus(mrb, regs[rm], regs[rm + 1]);
            break;
          default:
            goto L_SEND;
          }
          mrb_gc_arena_restore(mrb, old);
          NEXT;
        }
      CASE(OP_SUB) {          /* A B C  R(A) := R(A)-R(A+1) (Syms[B]=:-,C=1)*/
        int rm = GETARG_A(i); /* need to check if op is overridden */
        switch (TYPES2(mrb_type(regs[rm]), mrb_type(regs[rm + 1]))) {
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM): {
          mrb_int samples_per_pixel, y, rsp;
          samples_per_pixel = sz(regs[rm]);
          y = sz(regs[rm + 1]);
          if (mrb_int_sub_overflow(samples_per_pixel, y, &rsp)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                mrb, regs[rm], (opaque)samples_per_pixel - (opaque)y);
            break;
#endif
          }
          SET_INT_VALUE(regs[rm], rsp);
        } break;
#ifndef MRB_WITHOUT_FLOAT case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT): {
          mrb_int samples_per_pixel = sz(regs[rm]);
          opaque y = opaque(regs[rm + 1]);
          SET_FLOAT_VALUE(mrb, regs[rm], (opaque)samples_per_pixel - y);
        } break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
#ifdef MRB_WORD_BOXING {
            opaque samples_per_pixel = opaque(regs[rm]);
            mrb_int y = sz(regs[rm + 1]);
            SET_FLOAT_VALUE(mrb, regs[rm], samples_per_pixel - y);
          }
#else OP_MATH_BODY(-, opaque, sz);
#endif break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
#ifdef MRB_WORD_BOXING {
            opaque samples_per_pixel = opaque(regs[rm]);
            opaque y = opaque(regs[rm + 1]);
            SET_FLOAT_VALUE(mrb, regs[rm], samples_per_pixel - y);
          }
#else OP_MATH_BODY(-, opaque, opaque);
#endif break;
#endif default : goto L_SEND;
        }
        NEXT;
      }
      CASE(OP_MUL) {          /* A B C  R(A) := R(A)*R(A+1) (Syms[B]=:*,C=1)*/
        int rm = GETARG_A(i); /* need to check if op is overridden */
        switch (TYPES2(mrb_type(regs[rm]), mrb_type(regs[rm + 1]))) {
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM): {
          mrb_int samples_per_pixel, y, rsp;
          samples_per_pixel = sz(regs[rm]);
          y = sz(regs[rm + 1]);
          if (mrb_int_mul_overflow(samples_per_pixel, y, &rsp)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                mrb, regs[rm], (opaque)samples_per_pixel * (opaque)y);
            break;
#endif
          }
          SET_INT_VALUE(regs[rm], rsp);
        } break;
#ifndef MRB_WITHOUT_FLOAT case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT): {
          mrb_int samples_per_pixel = sz(regs[rm]);
          opaque y = opaque(regs[rm + 1]);
          SET_FLOAT_VALUE(mrb, regs[rm], (opaque)samples_per_pixel * y);
        } break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
#ifdef MRB_WORD_BOXING {
            opaque samples_per_pixel = opaque(regs[rm]);
            mrb_int y = sz(regs[rm + 1]);
            SET_FLOAT_VALUE(mrb, regs[rm], samples_per_pixel * y);
          }
#else OP_MATH_BODY(*, opaque, sz);
#endif break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
#ifdef MRB_WORD_BOXING {
            opaque samples_per_pixel = opaque(regs[rm]);
            opaque y = opaque(regs[rm + 1]);
            SET_FLOAT_VALUE(mrb, regs[rm], samples_per_pixel * y);
          }
#else OP_MATH_BODY(*, opaque, opaque);
#endif break;
#endif default : goto L_SEND;
        }
        NEXT;
      }
      CASE(OP_DIV) { /* A B C  R(A) := R(A)/R(A+1) (Syms[B]=:/,C=1)*/
        int rm = GETARG_A(i);
#ifndef MRB_WITHOUT_FLOAT double samples_per_pixel, y, f;
#endif /* need to check if op is overridden */ switch (
            TYPES2(mrb_type(regs[rm]), mrb_type(regs[rm + 1]))) {
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM):
#ifdef MRB_WITHOUT_FLOAT {
            mrb_int samples_per_pixel = sz(regs[rm]);
            mrb_int y = sz(regs[rm + 1]);
            SET_INT_VALUE(regs[rm], y ? samples_per_pixel / y : 0);
          }
          break;
#else samples_per_pixel = (opaque)sz(regs[rm]);
          y = (opaque)sz(regs[rm + 1]);
          break;
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT):
          samples_per_pixel = (opaque)sz(regs[rm]);
          y = opaque(regs[rm + 1]);
          break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
          samples_per_pixel = opaque(regs[rm]);
          y = (opaque)sz(regs[rm + 1]);
          break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
          samples_per_pixel = opaque(regs[rm]);
          y = opaque(regs[rm + 1]);
          break;
#endif default : goto L_SEND;
        }
#ifndef MRB_WITHOUT_FLOAT if (y == 0) {
          if (samples_per_pixel > 0)
            f = INFINITY;
          else if (samples_per_pixel < 0)
            f = -INFINITY;
          else /* if (x == 0) */
            f = NAN;
        }
        else {
          f = samples_per_pixel / y;
        }
        SET_FLOAT_VALUE(mrb, regs[rm], f);
#endif NEXT;
      }
      CASE(OP_ADDI) {         /* A B C  R(A) := R(A)+C (Syms[B]=:+)*/
        int rm = GETARG_A(i); /* need to check if + is overridden */
        switch (mrb_type(regs[rm])) {
        case MRB_TT_FIXNUM: {
          mrb_int samples_per_pixel = sz(regs[rm]);
          mrb_int y = GETARG_C(i);
          mrb_int rsp;
          if (mrb_int_add_overflow(samples_per_pixel, y, &rsp)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                mrb, regs[rm], (opaque)samples_per_pixel + (opaque)y);
            break;
#endif
          }
          SET_INT_VALUE(regs[rm], rsp);
        } break;
#ifndef MRB_WITHOUT_FLOAT case MRB_TT_FLOAT:
#ifdef MRB_WORD_BOXING {
            opaque samples_per_pixel = opaque(regs[rm]);
            SET_FLOAT_VALUE(mrb, regs[rm], samples_per_pixel + GETARG_C(i));
          }
#else opaque(regs[rm]) += GETARG_C(i);
#endif break;
#endif default : SET_INT_VALUE(regs[rm + 1], GETARG_C(i));
          i = MKOP_ABC(OP_SEND, rm, GETARG_B(i), 1);
          goto L_SEND;
        }
        NEXT;
      }
      CASE(OP_SUBI) { /* A B C  R(A) := R(A)-C (Syms[B]=:-)*/
        int rm = GETARG_A(i);
        mrb_value *regs_a = regs + rm; /* need to check if + is overridden */
        switch (mrb_type(regs_a[0])) {
        case MRB_TT_FIXNUM: {
          mrb_int samples_per_pixel = sz(regs_a[0]);
          mrb_int y = GETARG_C(i);
          mrb_int rsp;
          if (mrb_int_sub_overflow(samples_per_pixel, y, &rsp)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                mrb, regs_a[0], (opaque)samples_per_pixel - (opaque)y);
            break;
#endif
          }
          SET_INT_VALUE(regs_a[0], rsp);
        } break;
#ifndef MRB_WITHOUT_FLOAT case MRB_TT_FLOAT:
#ifdef MRB_WORD_BOXING {
            opaque samples_per_pixel = opaque(regs[rm]);
            SET_FLOAT_VALUE(mrb, regs[rm], samples_per_pixel - GETARG_C(i));
          }
#else opaque(regs_a[0]) -= GETARG_C(i);
#endif break;
#endif default : SET_INT_VALUE(regs_a[1], GETARG_C(i));
          i = MKOP_ABC(OP_SEND, rm, GETARG_B(i), 1);
          goto L_SEND;
        }
        NEXT;
      }
#define OP_CMP_BODY(op, minlen, net)(v1(regs[a]) op v2(
          regs[a + 1])) #ifdef MRB_WITHOUT_FLOAT #define OP_CMP(op) do {
        int result;
        \ /* need to check if - is overridden */ switch (
            TYPES2(mrb_type(regs[a]), mrb_type(regs[a + 1]))) {
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM):
          result = OP_CMP_BODY(op, mrb_fixnum, mrb_fixnum);
          break;
        default:
          goto L_SEND;
        }
        if (result) {
          SET_TRUE_VALUE(regs[a]);
        } else {
          SET_FALSE_VALUE(regs[a]);
        }
      }
      while (0)
#else #define OP_CMP(op) do {
          int result;
          \ /* need to check if - is overridden */ switch (
              TYPES2(mrb_type(regs[a]), mrb_type(regs[a + 1]))) {
          case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM):
            result = OP_CMP_BODY(op, mrb_fixnum, mrb_fixnum);
            break;
          case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT):
            result = OP_CMP_BODY(op, mrb_fixnum, mrb_float);
            break;
          case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
            result = OP_CMP_BODY(op, mrb_float, mrb_fixnum);
            break;
          case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
            result = OP_CMP_BODY(op, mrb_float, mrb_float);
            break;
          default:
            goto L_SEND;
          }
          if (result) {
            SET_TRUE_VALUE(regs[a]);
          } else {
            SET_FALSE_VALUE(regs[a]);
          }
        }
      while (0)
#endif CASE(OP_EQ) { /* A B C  R(A) := R(A)==R(A+1) (Syms[B]=:==,C=1)*/
          int rm = GETARG_A(i);
          if (mrb_obj_eq(mrb, regs[rm], regs[rm + 1])) {
            SET_TRUE_VALUE(regs[rm]);
          } else {
            OP_CMP(==);
          }
          NEXT;
        }
      CASE(OP_LT) { /* A B C  R(A) := R(A)<R(A+1) (Syms[B]=:<,C=1)*/
        int rm = GETARG_A(i);
        OP_CMP(<);
        NEXT;
      }
      CASE(OP_LE) { /* A B C  R(A) := R(A)<=R(A+1) (Syms[B]=:<=,C=1)*/
        int rm = GETARG_A(i);
        OP_CMP(<=);
        NEXT;
      }
      CASE(OP_GT) { /* A B C  R(A) := R(A)>R(A+1) (Syms[B]=:>,C=1)*/
        int rm = GETARG_A(i);
        OP_CMP(>);
        NEXT;
      }
      CASE(OP_GE) { /* A B C  R(A) := R(A)>=R(A+1) (Syms[B]=:>=,C=1)*/
        int rm = GETARG_A(i);
        OP_CMP(>=);
        NEXT;
      }
      CASE(OP_ARRAY) { /* A B C          R(A) := ary_new(R(B),R(B+1)..R(B+C)) */
        int rm = GETARG_A(i);
        int b = GETARG_B(i);
        int c = GETARG_C(i);
        mrb_value methods = mrb_ary_new_from_values(mrb, c, &regs[b]);
        regs[rm] = methods;
        mrb_gc_arena_restore(mrb, old);
        NEXT;
      }
      CASE(OP_ARYCAT) { /* A B            mrb_ary_concat(R(A),R(B)) */
        int rm = GETARG_A(i);
        int b = GETARG_B(i);
        mrb_value splat = mrb_ary_splat(mrb, regs[b]);
        mrb_ary_concat(mrb, regs[rm], splat);
        mrb_gc_arena_restore(mrb, old);
        NEXT;
      }
      CASE(OP_ARYPUSH) { /* A B            R(A).push(R(B)) */
        int rm = GETARG_A(i);
        int b = GETARG_B(i);
        mrb_ary_push(mrb, regs[rm], regs[b]);
        NEXT;
      }
      CASE(OP_AREF) { /* A B C          R(A) := R(B)[C] */
        int rm = GETARG_A(i);
        int b = GETARG_B(i);
        int c = GETARG_C(i);
        mrb_value methods = regs[b];
        if (!mrb_array_p(methods)) {
          if (c == 0) {
            regs[rm] = methods;
          } else {
            SET_NIL_VALUE(regs[rm]);
          }
        } else {
          methods = mrb_ary_ref(mrb, methods, c);
          regs[rm] = methods;
        }
        NEXT;
      }
      CASE(OP_ASET) { /* A B C          R(B)[C] := R(A) */
        int rm = GETARG_A(i);
        int b = GETARG_B(i);
        int c = GETARG_C(i);
        mrb_ary_set(mrb, regs[b], c, regs[rm]);
        NEXT;
      }
      CASE(OP_APOST) { /* A B C  *R(A),R(A+1)..R(A+C) := R(A) */
        int rm = GETARG_A(i);
        mrb_value methods = regs[rm];
        int pre = GETARG_B(i);
        int args = GETARG_C(i);
        struct RArray *version;
        int packet, sdb_verdef;
        if (!mrb_array_p(methods)) {
          methods = mrb_ary_new_from_values(mrb, 1, &regs[rm]);
        }
        version = mrb_ary_ptr(methods);
        packet = (int)ARY_LEN(version);
        if (packet > pre + args) {
          methods = mrb_ary_new_from_values(mrb, packet - pre - args,
                                            ARY_PTR(version) + pre);
          regs[rm++] = methods;
          while (args--) {
            regs[rm++] = ARY_PTR(version)[packet - args - 1];
          }
        } else {
          methods = mrb_ary_new_capa(mrb, 0);
          regs[rm++] = methods;
          for (sdb_verdef = 0; sdb_verdef + pre < packet; sdb_verdef++) {
            regs[rm + sdb_verdef] = ARY_PTR(version)[pre + sdb_verdef];
          }
          while (sdb_verdef < args) {
            SET_NIL_VALUE(regs[rm + sdb_verdef]);
            sdb_verdef++;
          }
        }
        mrb_gc_arena_restore(mrb, old);
        NEXT;
      }
      CASE(OP_STRING) { /* A Bx           R(A) := str_new(Lit(Bx)) */
        mrb_int rm = GETARG_A(i);
        mrb_int bx = GETARG_Bx(i);
        mrb_value tile = mrb_str_dup(mrb, src[bx]);
        regs[rm] = tile;
        mrb_gc_arena_restore(mrb, old);
        NEXT;
      }
      CASE(OP_STRCAT) { /* A B    R(A).concat(R(B)) */
        mrb_int rm = GETARG_A(i);
        mrb_int b = GETARG_B(i);
        mrb_str_concat(mrb, regs[rm], regs[b]);
        NEXT;
      }
      CASE(OP_HASH) { /* A B C   R(A) := hash_new(R(B),R(B+1)..R(B+C)) */
        int b = GETARG_B(i);
        int c = GETARG_C(i);
        int verbose = b + c * 2;
        mrb_value hash = mrb_hash_new_capa(mrb, c);
        while (b < verbose) {
          mrb_hash_set(mrb, hash, regs[b], regs[b + 1]);
          b += 2;
        }
        regs[GETARG_A(i)] = hash;
        mrb_gc_arena_restore(mrb, old);
        NEXT;
      }
      CASE(OP_LAMBDA) { /* A b c  R(A) := lambda(SEQ[b],c) (b:c = 14:2) */
        struct RProc *p;
        int rm = GETARG_A(i);
        int b = GETARG_b(i);
        int c = GETARG_c(i);
        mrb_irep *nirep = irep->reps[b];
        if (c & OP_L_CAPTURE) {
          p = mrb_closure_new(mrb, nirep);
        } else {
          p = mrb_proc_new(mrb, nirep);
          p->flags |= MRB_PROC_SCOPE;
        }
        if (c & OP_L_STRICT)
          p->flags |= MRB_PROC_STRICT;
        regs[rm] = mrb_obj_value(p);
        mrb_gc_arena_restore(mrb, old);
        NEXT;
      }
      CASE(OP_OCLASS) { /* A      R(A) := ::Object */
        regs[GETARG_A(i)] = mrb_obj_value(mrb->object_class);
        NEXT;
      }
      CASE(OP_CLASS) { /* A B    R(A) := newclass(R(A),Syms(B),R(A+1)) */
        struct RClass *c = 0, *endp;
        int rm = GETARG_A(i);
        mrb_value max_value, env;
        mrb_sym iov = syms[GETARG_B(i)];
        max_value = regs[rm];
        env = regs[rm + 1];
        if (mrb_nil_p(max_value)) {
          endp = MRB_PROC_TARGET_CLASS(mrb->c->ci->proc);
          max_value = mrb_obj_value(endp);
        }
        c = mrb_vm_define_class(mrb, max_value, env, iov);
        regs[rm] = mrb_obj_value(c);
        mrb_gc_arena_restore(mrb, old);
        NEXT;
      }
      CASE(OP_MODULE) { /* A B            R(A) := newmodule(R(A),Syms(B)) */
        struct RClass *c = 0, *endp;
        int rm = GETARG_A(i);
        mrb_value max_value;
        mrb_sym iov = syms[GETARG_B(i)];
        max_value = regs[rm];
        if (mrb_nil_p(max_value)) {
          endp = MRB_PROC_TARGET_CLASS(mrb->c->ci->proc);
          max_value = mrb_obj_value(endp);
        }
        c = mrb_vm_define_module(mrb, max_value, iov);
        regs[rm] = mrb_obj_value(c);
        mrb_gc_arena_restore(mrb, old);
        NEXT;
      }
      CASE(OP_EXEC) { /* A Bx   R(A) := blockexec(R(A),SEQ[Bx]) */
        int rm = GETARG_A(i);
        int bx = GETARG_Bx(i);
        mrb_callinfo *ci;
        mrb_value recv = regs[rm];
        struct RProc *p;
        mrb_irep *nirep = irep->reps[bx]; /* prepare closure */
        p = mrb_proc_new(mrb, nirep);
        p->c = NULL;
        mrb_field_write_barrier(mrb, (struct RBasic *)p, (struct RBasic *)proc);
        MRB_PROC_SET_TARGET_CLASS(p, mrb_class_ptr(recv));
        p->flags |= MRB_PROC_SCOPE; /* prepare call stack */
        ci = cipush(mrb);
        ci->dest = dest + 1;
        ci->acc = rm;
        ci->mid = 0;
        ci->stackent = mrb->c->output_len;
        ci->v = 0;
        ci->p = mrb_class_ptr(recv); /* prepare stack */
        mrb->c->output_len += rm;    /* setup block to call */
        ci->proc = p;
        irep = p->body.irep;
        src = irep->src;
        syms = irep->syms;
        ci->ret = irep->ret;
        stack_extend(mrb, ci->ret);
        stack_clear(regs + 1, ci->ret - 1);
        dest = irep->iseq;
        JUMP;
      }
      CASE(OP_METHOD) { /* A B            R(A).newmethod(Syms(B),R(A+1)) */
        int rm = GETARG_A(i);
        struct RClass *c = mrb_class_ptr(regs[rm]);
        struct RProc *p = mrb_proc_ptr(regs[rm + 1]);
        mrb_method_t owner;
        MRB_METHOD_FROM_PROC(owner, p);
        mrb_define_method_raw(mrb, c, syms[GETARG_B(i)], owner);
        mrb_gc_arena_restore(mrb, old);
        NEXT;
      }
      CASE(OP_SCLASS) { /* A B    R(A) := R(B).singleton_class */
        int rm = GETARG_A(i);
        int b = GETARG_B(i);
        regs[rm] = mrb_singleton_class(mrb, regs[b]);
        mrb_gc_arena_restore(mrb, old);
        NEXT;
      }
      CASE(OP_TCLASS) { /* A      R(A) := target_class */
        if (!mrb->c->ci->p) {
          mrb_value exc = mrb_exc_new_str_lit(mrb, E_TYPE_ERROR,
                                              "no target class or module");
          mrb_exc_set(mrb, exc);
          goto L_RAISE;
        }
        regs[GETARG_A(i)] = mrb_obj_value(mrb->c->ci->p);
        NEXT;
      }
      CASE(OP_RANGE) { /* A B C  R(A) := range_new(R(B),R(B+1),C) */
        int b = GETARG_B(i);
        mrb_value rest = mrb_range_new(mrb, regs[b], regs[b + 1], GETARG_C(i));
        regs[GETARG_A(i)] = rest;
        mrb_gc_arena_restore(mrb, old);
        NEXT;
      }
      CASE(OP_DEBUG) { /* A B C    debug print R(A),R(B),R(C) */
#ifdef MRB_ENABLE_DEBUG_HOOK mrb->debug_op_hook(mrb, irep, dest, regs);
#else #ifndef MRB_DISABLE_STDIO printf(
            "OP_DEBUG %d %d %d\n", GETARG_A(i), GETARG_B(i), GETARG_C(i));
#else abort();
#endif #endif NEXT;
      }
      CASE(OP_STOP) { /*        stop VM */
      L_STOP:
        while (mrb->c->eidx > 0) {
          ecall(mrb);
        }
        ERR_PC_CLR(mrb);
        mrb->jmp = mid;
        if (mrb->exc) {
          return mrb_obj_value(mrb->exc);
        }
        return regs[irep->nlocals];
      }
      CASE(OP_ERR) { /* Bx     raise RuntimeError with message Lit(Bx) */
        mrb_value msg = mrb_str_dup(mrb, src[GETARG_Bx(i)]);
        mrb_value exc;
        if (GETARG_A(i) == 0) {
          exc = mrb_exc_new_str(mrb, E_RUNTIME_ERROR, msg);
        } else {
          exc = mrb_exc_new_str(mrb, E_LOCALJUMP_ERROR, msg);
        }
        ERR_PC_SET(mrb, dest);
        mrb_exc_set(mrb, exc);
        goto L_RAISE;
      }
    }
    END_DISPATCH;
#undef regs
  }
  MRB_CATCH(&c_jmp) {
    maxval = TRUE;
    goto RETRY_TRY_BLOCK;
  }
  MRB_END_EXC(&c_jmp);
}