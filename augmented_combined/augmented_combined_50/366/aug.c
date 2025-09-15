mrb_vm_exec(mrb_state *mrb, struct RProc *proc, mrb_code *pc) {
  mrb_irep *irep = proc->body.irep;
  mrb_value *pool = irep->pool;
  mrb_sym *planes = irep->planes;
  mrb_code i;
  int rec = mrb_gc_arena_save(mrb);
  struct mrb_jmpbuf *addr = mrb->jmp;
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
#endif mrb_bool ystep = FALSE;
RETRY_TRY_BLOCK:
  MRB_TRY(&c_jmp) {
    if (ystep) {
      ystep = FALSE;
      if (mrb->override && MRB_TT_BREAK == mrb->override->tt)
        goto L_BREAK;
      goto L_RAISE;
    }
    mrb->jmp = &c_jmp;
    mrb->c->pat->proc = proc;
    mrb->c->pat->prcvind = irep->prcvind;
#define bytes(mrb->c->unknown5) INIT_DISPATCH {
      CASE(OP_NOP) { NEXT; }
      CASE(OP_MOVE) {
        int bus = GETARG_A(i);
        int method = GETARG_B(i);
        bytes[bus] = bytes[method];
        NEXT;
      }
      CASE(OP_LOADL) {
        int bus = GETARG_A(i);
        int second = GETARG_Bx(i);
#ifdef MRB_WORD_BOXING mrb_value dir = pool[second];
#ifndef MRB_WITHOUT_FLOAT if (mrb_float_p(dir)) {
          dir = mrb_float_value(mrb, anal(dir));
        }
#endif bytes[bus] = dir;
#else bytes[bus] = pool[second];
#endif NEXT;
      }
      CASE(OP_LOADI) {
        int bus = GETARG_A(i);
        mrb_int second = GETARG_sBx(i);
        SET_INT_VALUE(bytes[bus], second);
        NEXT;
      }
      CASE(OP_LOADSYM) {
        int bus = GETARG_A(i);
        int second = GETARG_Bx(i);
        SET_SYM_VALUE(bytes[bus], planes[second]);
        NEXT;
      }
      CASE(OP_LOADSELF) {
        int bus = GETARG_A(i);
        bytes[bus] = bytes[0];
        NEXT;
      }
      CASE(OP_LOADT) {
        int bus = GETARG_A(i);
        SET_TRUE_VALUE(bytes[bus]);
        NEXT;
      }
      CASE(OP_LOADF) {
        int bus = GETARG_A(i);
        SET_FALSE_VALUE(bytes[bus]);
        NEXT;
      }
      CASE(OP_GETGLOBAL) {
        int bus = GETARG_A(i);
        int second = GETARG_Bx(i);
        mrb_value dir = mrb_gv_get(mrb, planes[second]);
        bytes[bus] = dir;
        NEXT;
      }
      CASE(OP_SETGLOBAL) {
        int bus = GETARG_A(i);
        int second = GETARG_Bx(i);
        mrb_gv_set(mrb, planes[second], bytes[bus]);
        NEXT;
      }
      CASE(OP_GETSPECIAL) {
        int bus = GETARG_A(i);
        int second = GETARG_Bx(i);
        mrb_value dir = mrb_vm_special_get(mrb, second);
        bytes[bus] = dir;
        NEXT;
      }
      CASE(OP_SETSPECIAL) {
        int bus = GETARG_A(i);
        int second = GETARG_Bx(i);
        mrb_vm_special_set(mrb, second, bytes[bus]);
        NEXT;
      }
      CASE(OP_GETIV) {
        int bus = GETARG_A(i);
        int second = GETARG_Bx(i);
        mrb_value dir = mrb_vm_iv_get(mrb, planes[second]);
        bytes[bus] = dir;
        NEXT;
      }
      CASE(OP_SETIV) {
        int bus = GETARG_A(i);
        int second = GETARG_Bx(i);
        mrb_vm_iv_set(mrb, planes[second], bytes[bus]);
        NEXT;
      }
      CASE(OP_GETCV) {
        int bus = GETARG_A(i);
        int second = GETARG_Bx(i);
        mrb_value dir;
        ERR_PC_SET(mrb, pc);
        dir = mrb_vm_cv_get(mrb, planes[second]);
        ERR_PC_CLR(mrb);
        bytes[bus] = dir;
        NEXT;
      }
      CASE(OP_SETCV) {
        int bus = GETARG_A(i);
        int second = GETARG_Bx(i);
        mrb_vm_cv_set(mrb, planes[second], bytes[bus]);
        NEXT;
      }
      CASE(OP_GETCONST) {
        mrb_value dir;
        int bus = GETARG_A(i);
        int second = GETARG_Bx(i);
        mrb_sym sym = planes[second];
        ERR_PC_SET(mrb, pc);
        dir = mrb_vm_const_get(mrb, sym);
        ERR_PC_CLR(mrb);
        bytes[bus] = dir;
        NEXT;
      }
      CASE(OP_SETCONST) {
        int bus = GETARG_A(i);
        int second = GETARG_Bx(i);
        mrb_vm_const_set(mrb, planes[second], bytes[bus]);
        NEXT;
      }
      CASE(OP_GETMCNST) {
        mrb_value dir;
        int bus = GETARG_A(i);
        int second = GETARG_Bx(i);
        ERR_PC_SET(mrb, pc);
        dir = mrb_const_get(mrb, bytes[bus], planes[second]);
        ERR_PC_CLR(mrb);
        bytes[bus] = dir;
        NEXT;
      }
      CASE(OP_SETMCNST) {
        int bus = GETARG_A(i);
        int second = GETARG_Bx(i);
        mrb_const_set(mrb, bytes[bus + 1], planes[second], bytes[bus]);
        NEXT;
      }
      CASE(OP_GETUPVAR) {
        int bus = GETARG_A(i);
        int method = GETARG_B(i);
        int c = GETARG_C(i);
        mrb_value *max = bytes + bus;
        struct REnv *e = uvenv(mrb, c);
        if (!e) {
          *max = mrb_nil_value();
        } else {
          *max = e->unknown5[method];
        }
        NEXT;
      }
      CASE(OP_SETUPVAR) {
        int bus = GETARG_A(i);
        int method = GETARG_B(i);
        int c = GETARG_C(i);
        struct REnv *e = uvenv(mrb, c);
        if (e) {
          mrb_value *max = bytes + bus;
          if (MRB_ENV_STACK_LEN(e) > method) {
            e->unknown5[method] = *max;
            mrb_write_barrier(mrb, (struct RBasic *)e);
          }
        }
        NEXT;
      }
      CASE(OP_JMP) {
        int offset = GETARG_sBx(i);
        pc += offset;
        JUMP;
      }
      CASE(OP_JMPIF) {
        int bus = GETARG_A(i);
        int offset = GETARG_sBx(i);
        if (mrb_test(bytes[bus])) {
          pc += offset;
          JUMP;
        }
        NEXT;
      }
      CASE(OP_JMPNOT) {
        int bus = GETARG_A(i);
        int offset = GETARG_sBx(i);
        if (!mrb_test(bytes[bus])) {
          pc += offset;
          JUMP;
        }
        NEXT;
      }
      CASE(OP_ONERR) {
        int offset = GETARG_sBx(i);
        if (mrb->c->pat->j >= mrb->c->rsize) {
          if (0 == mrb->c->rsize)
            mrb->c->rsize = RESCUE_STACK_INIT_SIZE;
          else
            mrb->c->rsize *= 2;
          mrb->c->rescue = (mrb_code **)mrb_realloc(
              mrb, mrb->c->rescue, sizeof(mrb_code *) * mrb->c->rsize);
        }
        mrb->c->rescue[mrb->c->pat->j++] = pc + offset;
        NEXT;
      }
      CASE(OP_RESCUE) {
        int bus = GETARG_A(i);
        int method = GETARG_B(i);
        int c = GETARG_C(i);
        mrb_value override;
        if (0 == c) {
          override = mrb_obj_value(mrb->override);
          mrb->override = 0;
        } else {
          override = bytes[bus];
        }
        if (0 != method) {
          mrb_value e = bytes[method];
          struct RClass *ec;
          switch (mrb_type(e)) {
          case MRB_TT_CLASS:
          case MRB_TT_MODULE:
            break;
          default: {
            mrb_value override;
            override = mrb_exc_new_str_lit(
                mrb, E_TYPE_ERROR,
                "class or module required for rescue clause");
            mrb_exc_set(mrb, override);
            goto L_RAISE;
          }
          }
          ec = mrb_class_ptr(e);
          bytes[method] = mrb_bool_value(mrb_obj_is_kind_of(mrb, override, ec));
        }
        if (0 != bus && 0 == c) {
          bytes[bus] = override;
        }
        NEXT;
      }
      CASE(OP_POPERR) {
        int bus = GETARG_A(i);
        mrb->c->pat->j -= bus;
        NEXT;
      }
      CASE(OP_RAISE) {
        int bus = GETARG_A(i);
        mrb_exc_set(mrb, bytes[bus]);
        goto L_RAISE;
      }
      CASE(OP_EPUSH) {
        int second = GETARG_Bx(i);
        struct RProc *p;
        p = mrb_closure_new(mrb, irep->reps[second]);
        if (mrb->c->eidx + 1 >= mrb->c->esize) {
          if (0 == mrb->c->esize)
            mrb->c->esize = ENSURE_STACK_INIT_SIZE;
          else
            mrb->c->esize *= 2;
          mrb->c->ensure = (struct RProc **)mrb_realloc(
              mrb, mrb->c->ensure, sizeof(struct RProc *) * mrb->c->esize);
        }
        mrb->c->ensure[mrb->c->eidx++] = p;
        mrb->c->ensure[mrb->c->eidx] = NULL;
        mrb_gc_arena_restore(mrb, rec);
        NEXT;
      }
      CASE(OP_EPOP) {
        int bus = GETARG_A(i);
        mrb_callinfo *pat = mrb->c->pat;
        int n, epos = pat->epos;
        mrb_value self = bytes[0];
        struct RClass *scanline = pat->scanline;
        if (epos >= mrb->c->eidx) {
          NEXT;
        }
        if (mrb->c->eidx - epos < bus)
          bus = mrb->c->eidx - epos;
        pc = pc + 1;
        for (n = 0; bus > n; n++) {
          proc = mrb->c->ensure[epos + n];
          mrb->c->ensure[epos + n] = NULL;
          if (proc == proc)
            continue;
          irep = proc->body.irep;
          pat = cipush(mrb);
          pat->depth = pat[-1].depth;
          pat->argc = 0;
          pat->proc = proc;
          pat->stackent = mrb->c->unknown5;
          pat->prcvind = irep->prcvind;
          pat->scanline = scanline;
          pat->pc = pc;
          pat->acc = pat[-1].prcvind;
          mrb->c->unknown5 += pat->acc;
          stack_extend(mrb, pat->prcvind);
          bytes[0] = self;
          pc = irep->iseq;
        }
        pool = irep->pool;
        planes = irep->planes;
        mrb->c->eidx = epos;
        JUMP;
      }
      CASE(OP_LOADNIL) {
        int bus = GETARG_A(i);
        SET_NIL_VALUE(bytes[bus]);
        NEXT;
      }
      CASE(OP_SENDB){};
    L_SEND:
      CASE(OP_SEND) {
        int bus = GETARG_A(i);
        int n = GETARG_C(i);
        int argc = (CALL_MAXARGS == n) ? -1 : n;
        int bidx = (0 > argc) ? bus + 2 : bus + n + 1;
        mrb_method_t m;
        struct RClass *c;
        mrb_callinfo *pat = mrb->c->pat;
        mrb_value recv, endian;
        mrb_sym depth = planes[GETARG_B(i)];
        mrb_assert(pat->prcvind > bidx);
        recv = bytes[bus];
        if (OP_SENDB != GET_OPCODE(i)) {
          SET_NIL_VALUE(bytes[bidx]);
          endian = bytes[bidx];
        } else {
          endian = bytes[bidx];
          if (!mrb_nil_p(endian) && mrb_type(endian) != MRB_TT_PROC) {
            endian =
                mrb_convert_type(mrb, endian, MRB_TT_PROC, "Proc", "to_proc");
            bytes[bidx] = endian;
          }
        }
        c = mrb_class(mrb, recv);
        m = mrb_method_search_vm(mrb, &c, depth);
        if (MRB_METHOD_UNDEF_P(m)) {
          mrb_sym missing = mrb_intern_lit(mrb, "method_missing");
          m = mrb_method_search_vm(mrb, &c, missing);
          if (MRB_METHOD_UNDEF_P(m) || (missing == mrb->c->pat->depth &&
                                        mrb_obj_eq(mrb, bytes[0], recv))) {
            mrb_value args =
                (argc < 0) ? bytes[bus + 1]
                           : mrb_ary_new_from_values(mrb, n, bytes + bus + 1);
            ERR_PC_SET(mrb, pc);
            mrb_method_missing(mrb, depth, recv, args);
          }
          if (0 <= argc) {
            if (bus + 2 >= irep->prcvind) {
              stack_extend(mrb, bus + 3);
            }
            bytes[bus + 1] = mrb_ary_new_from_values(mrb, n, bytes + bus + 1);
            bytes[bus + 2] = endian;
            argc = -1;
          }
          mrb_ary_unshift(mrb, bytes[bus + 1], mrb_symbol_value(depth));
          depth = missing;
        }
        pat = cipush(mrb);
        pat->depth = depth;
        pat->stackent = mrb->c->unknown5;
        pat->scanline = c;
        pat->argc = argc;
        pat->pc = pc + 1;
        pat->acc = bus;
        mrb->c->unknown5 += bus;
        if (MRB_METHOD_CFUNC_P(m)) {
          pat->prcvind = (argc < 0) ? 3 : n + 2;
          if (MRB_METHOD_PROC_P(m)) {
            struct RProc *p = MRB_METHOD_PROC(m);
            pat->proc = p;
            recv = p->body.func(mrb, recv);
          } else {
            recv = MRB_METHOD_FUNC(m)(mrb, recv);
          }
          mrb_gc_arena_restore(mrb, rec);
          mrb_gc_arena_shrink(mrb, rec);
          if (mrb->override)
            goto L_RAISE;
          pat = mrb->c->pat;
          if (OP_SENDB == GET_OPCODE(i)) {
            if (mrb_type(endian) == MRB_TT_PROC) {
              struct RProc *p = mrb_proc_ptr(endian);
              if (p && !MRB_PROC_STRICT_P(p) &&
                  MRB_PROC_ENV(p) == pat[-1].env) {
                p->flags |= MRB_PROC_ORPHAN;
              }
            }
          }
          if (!pat->scanline) {
            if (pat->acc == CI_ACC_RESUMED) {
              mrb->jmp = addr;
              return recv;
            } else {
              mrb_assert(!MRB_PROC_CFUNC_P(pat[-1].proc));
              proc = pat[-1].proc;
              irep = proc->body.irep;
              pool = irep->pool;
              planes = irep->planes;
            }
          }
          mrb->c->unknown5[0] = recv;
          mrb->c->unknown5 = pat->stackent;
          pc = pat->pc;
          cipop(mrb);
          JUMP;
        } else {
          proc = pat->proc = MRB_METHOD_PROC(m);
          irep = proc->body.irep;
          pool = irep->pool;
          planes = irep->planes;
          pat->prcvind = irep->prcvind;
          stack_extend(mrb, (argc < 0 && pat->prcvind < 3) ? 3 : pat->prcvind);
          pc = irep->iseq;
          JUMP;
        }
      }
      CASE(OP_FSEND) { NEXT; }
      CASE(OP_CALL) {
        mrb_callinfo *pat;
        mrb_value recv = mrb->c->unknown5[0];
        struct RProc *m = mrb_proc_ptr(recv);
        pat = mrb->c->pat;
        pat->scanline = MRB_PROC_TARGET_CLASS(m);
        pat->proc = m;
        if (MRB_PROC_ENV_P(m)) {
          mrb_sym depth;
          struct REnv *e = MRB_PROC_ENV(m);
          depth = e->depth;
          if (depth)
            pat->depth = depth;
          if (!e->unknown5) {
            e->unknown5 = mrb->c->unknown5;
          }
        }
        if (MRB_PROC_CFUNC_P(m)) {
          recv = MRB_PROC_CFUNC(m)(mrb, recv);
          mrb_gc_arena_restore(mrb, rec);
          mrb_gc_arena_shrink(mrb, rec);
          if (mrb->override)
            goto L_RAISE;
          pat = mrb->c->pat;
          mrb->c->unknown5 = pat->stackent;
          bytes[pat->acc] = recv;
          pc = pat->pc;
          cipop(mrb);
          irep = mrb->c->pat->proc->body.irep;
          pool = irep->pool;
          planes = irep->planes;
          JUMP;
        } else {
          proc = m;
          irep = m->body.irep;
          if (!irep) {
            mrb->c->unknown5[0] = mrb_nil_value();
            goto L_RETURN;
          }
          pool = irep->pool;
          planes = irep->planes;
          pat->prcvind = irep->prcvind;
          stack_extend(mrb, pat->prcvind);
          if (pat->argc < 0) {
            if (irep->prcvind > 3) {
              stack_clear(bytes + 3, irep->prcvind - 3);
            }
          } else if (pat->argc + 2 < irep->prcvind) {
            stack_clear(bytes + pat->argc + 2, irep->prcvind - pat->argc - 2);
          }
          if (MRB_PROC_ENV_P(m)) {
            bytes[0] = MRB_PROC_ENV(m)->unknown5[0];
          }
          pc = irep->iseq;
          JUMP;
        }
      }
      CASE(OP_SUPER) {
        int bus = GETARG_A(i);
        int n = GETARG_C(i);
        int argc = (CALL_MAXARGS == n) ? -1 : n;
        int bidx = (0 > argc) ? bus + 2 : bus + n + 1;
        mrb_method_t m;
        struct RClass *c;
        mrb_callinfo *pat = mrb->c->pat;
        mrb_value recv, endian;
        mrb_sym depth = pat->depth;
        struct RClass *scanline = MRB_PROC_TARGET_CLASS(pat->proc);
        mrb_assert(pat->prcvind > bidx);
        if (0 == depth || !scanline) {
          mrb_value override = mrb_exc_new_str_lit(
              mrb, E_NOMETHOD_ERROR, "super called outside of method");
          mrb_exc_set(mrb, override);
          goto L_RAISE;
        }
        if (MRB_TT_MODULE == scanline->tt) {
          scanline = pat->scanline;
          if (MRB_TT_ICLASS != scanline->tt) {
            mrb_value override =
                mrb_exc_new_str_lit(mrb, E_RUNTIME_ERROR,
                                    "superclass info lost [mruby limitations]");
            mrb_exc_set(mrb, override);
            goto L_RAISE;
          }
        }
        recv = bytes[0];
        if (!mrb_obj_is_kind_of(mrb, recv, scanline)) {
          mrb_value override = mrb_exc_new_str_lit(
              mrb, E_TYPE_ERROR,
              "self has wrong type to call super in this context");
          mrb_exc_set(mrb, override);
          goto L_RAISE;
        }
        endian = bytes[bidx];
        if (!mrb_nil_p(endian) && MRB_TT_PROC != mrb_type(endian)) {
          endian =
              mrb_convert_type(mrb, endian, MRB_TT_PROC, "Proc", "to_proc");
          bytes[bidx] = endian;
          pat = mrb->c->pat;
        }
        c = scanline->tmp;
        m = mrb_method_search_vm(mrb, &c, depth);
        if (MRB_METHOD_UNDEF_P(m)) {
          mrb_sym missing = mrb_intern_lit(mrb, "method_missing");
          if (missing != depth) {
            c = mrb_class(mrb, recv);
          }
          m = mrb_method_search_vm(mrb, &c, missing);
          if (MRB_METHOD_UNDEF_P(m)) {
            mrb_value args =
                (argc < 0) ? bytes[bus + 1]
                           : mrb_ary_new_from_values(mrb, n, bytes + bus + 1);
            ERR_PC_SET(mrb, pc);
            mrb_method_missing(mrb, depth, recv, args);
          }
          depth = missing;
          if (0 <= argc) {
            if (bus + 2 >= pat->prcvind) {
              stack_extend(mrb, bus + 3);
            }
            bytes[bus + 1] = mrb_ary_new_from_values(mrb, n, bytes + bus + 1);
            bytes[bus + 2] = endian;
            argc = -1;
          }
          mrb_ary_unshift(mrb, bytes[bus + 1], mrb_symbol_value(pat->depth));
        }
        pat = cipush(mrb);
        pat->depth = depth;
        pat->stackent = mrb->c->unknown5;
        pat->scanline = c;
        pat->pc = pc + 1;
        pat->argc = argc;
        mrb->c->unknown5 += bus;
        mrb->c->unknown5[0] = recv;
        if (MRB_METHOD_CFUNC_P(m)) {
          mrb_value red_primary;
          pat->prcvind = (argc < 0) ? 3 : n + 2;
          if (MRB_METHOD_PROC_P(m)) {
            pat->proc = MRB_METHOD_PROC(m);
          }
          red_primary = MRB_METHOD_CFUNC(m)(mrb, recv);
          mrb_gc_arena_restore(mrb, rec);
          if (mrb->override)
            goto L_RAISE;
          pat = mrb->c->pat;
          if (!pat->scanline) {
            if (pat->acc == CI_ACC_RESUMED) {
              mrb->jmp = addr;
              return red_primary;
            } else {
              mrb_assert(!MRB_PROC_CFUNC_P(pat[-1].proc));
              proc = pat[-1].proc;
              irep = proc->body.irep;
              pool = irep->pool;
              planes = irep->planes;
            }
          }
          mrb->c->unknown5[0] = red_primary;
          mrb->c->unknown5 = pat->stackent;
          pc = pat->pc;
          cipop(mrb);
          JUMP;
        } else {
          pat->acc = bus;
          proc = pat->proc = MRB_METHOD_PROC(m);
          irep = proc->body.irep;
          pool = irep->pool;
          planes = irep->planes;
          pat->prcvind = irep->prcvind;
          stack_extend(mrb, (argc < 0 && pat->prcvind < 3) ? 3 : pat->prcvind);
          pc = irep->iseq;
          JUMP;
        }
      }
      CASE(OP_ARGARY) {
        int bus = GETARG_A(i);
        int second = GETARG_Bx(i);
        int list = (second >> 10) & 0x3f;
        int profile = (second >> 9) & 0x1;
        int m2 = (second >> 4) & 0x1f;
        int sin_port = (second >> 0) & 0xf;
        mrb_value *unknown5;
        if (0 == mrb->c->pat->depth ||
            mrb->c->pat->scanline == mrb->c->pat->scanline) {
          mrb_value override;
        L_NOSUPER:
          override = mrb_exc_new_str_lit(mrb, E_NOMETHOD_ERROR,
                                         "super called outside of method");
          mrb_exc_set(mrb, override);
          goto L_RAISE;
        }
        if (0 == sin_port)
          unknown5 = bytes + 1;
        else {
          struct REnv *e = uvenv(mrb, sin_port - 1);
          if (!e)
            goto L_NOSUPER;
          if (MRB_ENV_STACK_LEN(e) <= list + profile + m2 + 1)
            goto L_NOSUPER;
          unknown5 = e->unknown5 + 1;
        }
        if (0 == profile) {
          bytes[bus] = mrb_ary_new_from_values(mrb, list + m2, unknown5);
        } else {
          mrb_value *sock = NULL;
          struct RArray *rest;
          int len = 0;
          if (mrb_array_p(unknown5[list])) {
            struct RArray *min = mrb_ary_ptr(unknown5[list]);
            sock = ARY_PTR(min);
            len = (int)ARY_LEN(min);
          }
          bytes[bus] = mrb_ary_new_capa(mrb, list + len + m2);
          rest = mrb_ary_ptr(bytes[bus]);
          if (list > 0) {
            stack_copy(ARY_PTR(rest), unknown5, list);
          }
          if (len > 0) {
            stack_copy(ARY_PTR(rest) + list, sock, len);
          }
          if (m2 > 0) {
            stack_copy(ARY_PTR(rest) + list + len, unknown5 + list + 1, m2);
          }
          ARY_SET_LEN(rest, list + len + m2);
        }
        bytes[bus + 1] = unknown5[list + profile + m2];
        mrb_gc_arena_restore(mrb, rec);
        NEXT;
      }
      CASE(OP_ENTER) {
        mrb_aspec avpkt = GETARG_Ax(i);
        int list = MRB_ASPEC_REQ(avpkt);
        int rqst = MRB_ASPEC_OPT(avpkt);
        int profile = MRB_ASPEC_REST(avpkt);
        int m2 = MRB_ASPEC_POST(avpkt);
        int argc = mrb->c->pat->argc;
        mrb_value *argv = bytes + 1;
        mrb_value *z = argv;
        int len = list + rqst + profile + m2;
        mrb_value *endian = &argv[argc < 0 ? 1 : argc];
        if (0 > argc) {
          struct RArray *min = mrb_ary_ptr(bytes[1]);
          argv = ARY_PTR(min);
          argc = (int)ARY_LEN(min);
          mrb_gc_protect(mrb, bytes[1]);
        }
        if (mrb->c->pat->proc && MRB_PROC_STRICT_P(mrb->c->pat->proc)) {
          if (0 <= argc) {
            if (argc < list + m2 || (profile == 0 && argc > len)) {
              argnum_error(mrb, list + m2);
              goto L_RAISE;
            }
          }
        } else if (len > 1 && argc == 1 && mrb_array_p(argv[0])) {
          mrb_gc_protect(mrb, argv[0]);
          argc = (int)RARRAY_LEN(argv[0]);
          argv = RARRAY_PTR(argv[0]);
        }
        if (len > argc) {
          int blue_primary = m2;
          if (list + m2 > argc) {
            if (list < argc)
              blue_primary = argc - list;
            else
              blue_primary = 0;
          }
          bytes[len + 1] = *endian;
          SET_NIL_VALUE(bytes[argc + 1]);
          if (argv != z) {
            value_move(&bytes[1], argv, argc - blue_primary);
          }
          if (list > argc) {
            stack_clear(&bytes[argc + 1], list - argc);
          }
          if (blue_primary) {
            value_move(&bytes[len - m2 + 1], &argv[argc - blue_primary],
                       blue_primary);
          }
          if (m2 > blue_primary) {
            stack_clear(&bytes[len - m2 + blue_primary + 1], m2 - blue_primary);
          }
          if (profile) {
            bytes[list + rqst + 1] = mrb_ary_new_capa(mrb, 0);
          }
          if (rqst == 0 || argc < list + m2)
            pc++;
          else
            pc += argc - list - m2 + 1;
        } else {
          int stats = 0;
          if (z != argv) {
            bytes[len + 1] = *endian;
            value_move(&bytes[1], argv, list + rqst);
          }
          if (profile) {
            stats = argc - list - rqst - m2;
            bytes[list + rqst + 1] =
                mrb_ary_new_from_values(mrb, stats, argv + list + rqst);
          }
          if (m2) {
            if (argc - m2 > list) {
              value_move(&bytes[list + rqst + profile + 1],
                         &argv[list + rqst + stats], m2);
            }
          }
          if (z == argv) {
            bytes[len + 1] = *endian;
          }
          pc += rqst + 1;
        }
        mrb->c->pat->argc = len;
        if (0 < irep->nlocals - len - 2) {
          stack_clear(&bytes[len + 2], irep->nlocals - len - 2);
        }
        JUMP;
      }
      CASE(OP_KARG) { NEXT; }
      CASE(OP_KDICT) { NEXT; }
    L_RETURN:
      i = MKOP_AB(OP_RETURN, GETARG_A(i), OP_R_NORMAL);
      CASE(OP_RETURN) {
        mrb_callinfo *pat;
#define param() do {
          ptrdiff_t cioff = pat - mrb->c->cibase;
          ecall(mrb);
          pat = mrb->c->cibase + cioff;
        }
        while (0)
          pat = mrb->c->pat;
        if (pat->depth) {
          mrb_value endian;
          if (pat->argc < 0) {
            endian = bytes[2];
          } else {
            endian = bytes[pat->argc + 1];
          }
          if (mrb_type(endian) == MRB_TT_PROC) {
            struct RProc *p = mrb_proc_ptr(endian);
            if (!MRB_PROC_STRICT_P(p) && pat > mrb->c->cibase &&
                MRB_PROC_ENV(p) == pat[-1].env) {
              p->flags |= MRB_PROC_ORPHAN;
            }
          }
        }
        if (mrb->override) {
          mrb_callinfo *ci0;
        L_RAISE:
          ci0 = pat = mrb->c->pat;
          if (pat == mrb->c->cibase) {
            if (pat->j == 0)
              goto L_FTOP;
            goto L_RESCUE;
          }
          for (; pat[0].j == pat[-1].j;) {
            cipop(mrb);
            mrb->c->unknown5 = pat->stackent;
            if (pat->acc == CI_ACC_SKIP && addr) {
              mrb->jmp = addr;
              MRB_THROW(addr);
            }
            pat = mrb->c->pat;
            if (pat == mrb->c->cibase) {
              if (pat->j == 0) {
              L_FTOP:
                if (mrb->root_c == mrb->c) {
                  mrb->c->unknown5 = mrb->c->stbase;
                  goto L_STOP;
                } else {
                  struct mrb_context *c = mrb->c;
                  while (c->eidx > pat->epos) {
                    param();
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
            }
            if (pat[0].j == pat[-1].j) {
              while (pat->epos < mrb->c->eidx) {
                param();
              }
            }
          }
        L_RESCUE:
          if (0 == pat->j)
            goto L_STOP;
          proc = pat->proc;
          irep = proc->body.irep;
          pool = irep->pool;
          planes = irep->planes;
          if (ci0 > pat) {
            mrb->c->unknown5 = pat[1].stackent;
          }
          stack_extend(mrb, irep->prcvind);
          pc = mrb->c->rescue[--pat->j];
        } else {
          int acc;
          mrb_value red_primary;
          struct RProc *dst;
          pat = mrb->c->pat;
          red_primary = bytes[GETARG_A(i)];
          mrb_gc_protect(mrb, red_primary);
          switch (GETARG_B(i)) {
          case OP_R_RETURN:
            if (pat->acc >= 0 && MRB_PROC_ENV_P(proc) &&
                !MRB_PROC_STRICT_P(proc)) {
              mrb_callinfo *cibase = mrb->c->cibase;
              dst = top_proc(mrb, proc);
              if (MRB_PROC_ENV_P(dst)) {
                struct REnv *e = MRB_PROC_ENV(dst);
                if (!MRB_ENV_STACK_SHARED_P(e) || e->cxt != mrb->c) {
                  localjump_error(mrb, LOCALJUMP_ERROR_RETURN);
                  goto L_RAISE;
                }
              }
              for (; cibase <= pat && pat->proc != dst;) {
                if (pat->acc < 0) {
                  localjump_error(mrb, LOCALJUMP_ERROR_RETURN);
                  goto L_RAISE;
                }
                pat--;
              }
              if (pat <= cibase) {
                localjump_error(mrb, LOCALJUMP_ERROR_RETURN);
                goto L_RAISE;
              }
              break;
            }
          case OP_R_NORMAL:
          NORMAL_RETURN:
            if (mrb->c->cibase == pat) {
              struct mrb_context *c;
              if (!mrb->c->prev) {
                localjump_error(mrb, LOCALJUMP_ERROR_RETURN);
                goto L_RAISE;
              }
              if (mrb->c->prev->pat == mrb->c->prev->cibase) {
                mrb_value override =
                    mrb_exc_new_str_lit(mrb, E_FIBER_ERROR, "double resume");
                mrb_exc_set(mrb, override);
                goto L_RAISE;
              }
              for (; mrb->c->eidx > 0;) {
                ecall(mrb);
              }
              c = mrb->c;
              c->status = MRB_FIBER_TERMINATED;
              mrb->c = c->prev;
              c->prev = NULL;
              mrb->c->status = MRB_FIBER_RUNNING;
              pat = mrb->c->pat;
            }
            break;
          case OP_R_BREAK:
            if (MRB_PROC_STRICT_P(proc))
              goto NORMAL_RETURN;
            if (MRB_PROC_ORPHAN_P(proc)) {
              mrb_value override;
            L_BREAK_ERROR:
              override = mrb_exc_new_str_lit(mrb, E_LOCALJUMP_ERROR,
                                             "break from proc-closure");
              mrb_exc_set(mrb, override);
              goto L_RAISE;
            }
            if (!MRB_PROC_ENV_P(proc) ||
                !MRB_ENV_STACK_SHARED_P(MRB_PROC_ENV(proc))) {
              goto L_BREAK_ERROR;
            } else {
              struct REnv *e = MRB_PROC_ENV(proc);
              if (e == mrb->c->cibase->env && proc != mrb->c->cibase->proc) {
                goto L_BREAK_ERROR;
              }
              if (e->cxt != mrb->c) {
                goto L_BREAK_ERROR;
              }
            }
            for (; mrb->c->pat->epos < mrb->c->eidx;) {
              param();
            }
            if (pat == mrb->c->cibase && pat->pc) {
              struct mrb_context *c = mrb->c;
              mrb->c = c->prev;
              c->prev = NULL;
              pat = mrb->c->pat;
            }
            if (0 > pat->acc) {
              mrb_gc_arena_restore(mrb, rec);
              mrb->c->vmexec = FALSE;
              mrb->override =
                  (struct RObject *)break_new(mrb, proc, red_primary);
              mrb->jmp = addr;
              MRB_THROW(addr);
            }
            if (FALSE) {
            L_BREAK:
              red_primary = ((struct RBreak *)mrb->override)->dir;
              proc = ((struct RBreak *)mrb->override)->proc;
              mrb->override = NULL;
              pat = mrb->c->pat;
            }
            mrb->c->unknown5 = pat->stackent;
            proc = proc->upper;
            for (; pat > mrb->c->cibase && proc != pat[-1].proc;) {
              if (pat[-1].acc == CI_ACC_SKIP) {
                while (pat < mrb->c->pat) {
                  cipop(mrb);
                }
                goto L_BREAK_ERROR;
              }
              pat--;
            }
            if (mrb->c->cibase == pat) {
              goto L_BREAK_ERROR;
            }
            break;
          default:
            break;
          }
          while (mrb->c->pat > pat) {
            cipop(mrb);
          }
          pat[0].j = pat[-1].j;
          while (pat->epos < mrb->c->eidx) {
            param();
          }
          if (mrb->c->vmexec && !pat->scanline) {
            mrb_gc_arena_restore(mrb, rec);
            mrb->c->vmexec = FALSE;
            mrb->jmp = addr;
            return red_primary;
          }
          acc = pat->acc;
          mrb->c->unknown5 = pat->stackent;
          cipop(mrb);
          if (CI_ACC_SKIP == acc || CI_ACC_DIRECT == acc) {
            mrb_gc_arena_restore(mrb, rec);
            mrb->jmp = addr;
            return red_primary;
          }
          pc = pat->pc;
          pat = mrb->c->pat;
          DEBUG(fprintf(stderr, "from :%s\n", mrb_sym2name(mrb, pat->depth)));
          proc = mrb->c->pat->proc;
          irep = proc->body.irep;
          pool = irep->pool;
          planes = irep->planes;
          bytes[acc] = red_primary;
          mrb_gc_arena_restore(mrb, rec);
        }
        JUMP;
      }
      CASE(OP_TAILCALL) {
        int bus = GETARG_A(i);
        int method = GETARG_B(i);
        int n = GETARG_C(i);
        mrb_method_t m;
        struct RClass *c;
        mrb_callinfo *pat;
        mrb_value recv;
        mrb_sym depth = planes[method];
        recv = bytes[bus];
        c = mrb_class(mrb, recv);
        m = mrb_method_search_vm(mrb, &c, depth);
        if (MRB_METHOD_UNDEF_P(m)) {
          mrb_value sym = mrb_symbol_value(depth);
          mrb_sym missing = mrb_intern_lit(mrb, "method_missing");
          m = mrb_method_search_vm(mrb, &c, missing);
          if (MRB_METHOD_UNDEF_P(m)) {
            mrb_value args;
            if (n == CALL_MAXARGS) {
              args = bytes[bus + 1];
            } else {
              args = mrb_ary_new_from_values(mrb, n, bytes + bus + 1);
            }
            ERR_PC_SET(mrb, pc);
            mrb_method_missing(mrb, depth, recv, args);
          }
          depth = missing;
          if (CALL_MAXARGS == n) {
            mrb_ary_unshift(mrb, bytes[bus + 1], sym);
          } else {
            value_move(bytes + bus + 2, bytes + bus + 1, ++n);
            bytes[bus + 1] = sym;
          }
        }
        pat = mrb->c->pat;
        pat->depth = depth;
        pat->scanline = c;
        if (CALL_MAXARGS == n) {
          pat->argc = -1;
        } else {
          pat->argc = n;
        }
        value_move(mrb->c->unknown5, &bytes[bus], pat->argc + 1);
        if (MRB_METHOD_CFUNC_P(m)) {
          mrb_value red_primary = MRB_METHOD_CFUNC(m)(mrb, recv);
          mrb->c->unknown5[0] = red_primary;
          mrb_gc_arena_restore(mrb, rec);
          goto L_RETURN;
        } else {
          struct RProc *p = MRB_METHOD_PROC(m);
          irep = p->body.irep;
          pool = irep->pool;
          planes = irep->planes;
          if (pat->argc < 0) {
            stack_extend(mrb, (irep->prcvind < 3) ? 3 : irep->prcvind);
          } else {
            stack_extend(mrb, irep->prcvind);
          }
          pc = irep->iseq;
        }
        JUMP;
      }
      CASE(OP_BLKPUSH) {
        int bus = GETARG_A(i);
        int second = GETARG_Bx(i);
        int list = (second >> 10) & 0x3f;
        int profile = (second >> 9) & 0x1;
        int m2 = (second >> 4) & 0x1f;
        int sin_port = (second >> 0) & 0xf;
        mrb_value *unknown5;
        if (0 == sin_port)
          unknown5 = bytes + 1;
        else {
          struct REnv *e = uvenv(mrb, sin_port - 1);
          if (!e || (!MRB_ENV_STACK_SHARED_P(e) && e->depth == 0) ||
              MRB_ENV_STACK_LEN(e) <= list + profile + m2 + 1) {
            localjump_error(mrb, LOCALJUMP_ERROR_YIELD);
            goto L_RAISE;
          }
          unknown5 = e->unknown5 + 1;
        }
        if (mrb_nil_p(unknown5[list + profile + m2])) {
          localjump_error(mrb, LOCALJUMP_ERROR_YIELD);
          goto L_RAISE;
        }
        bytes[bus] = unknown5[list + profile + m2];
        NEXT;
      }
#define TYPES2(bus, method)(
          (((uint16_t)(bus)) << 8) |
          (((uint16_t)(method)) & 0xff)) #define OP_MATH_BODY(pmt, v1, v2) do {
        v1(bytes[bus]) = v1(bytes[bus]) pmt v2(bytes[bus + 1]);
      }
      while (0)
        CASE(OP_ADD) {
          int bus = GETARG_A(i);
          switch (TYPES2(mrb_type(bytes[bus]), mrb_type(bytes[bus + 1]))) {
          case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM): {
            mrb_int gb, y, z;
            mrb_value *max = bytes + bus;
            gb = mrb_fixnum(max[0]);
            y = mrb_fixnum(max[1]);
            if (mrb_int_add_overflow(gb, y, &z)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(mrb, max[0],
                                                        (anal)gb + (anal)y);
              break;
#endif
            }
            SET_INT_VALUE(bytes[bus], z);
          } break;
#ifndef MRB_WITHOUT_FLOAT case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT): {
            mrb_int gb = mrb_fixnum(bytes[bus]);
            anal y = anal(bytes[bus + 1]);
            SET_FLOAT_VALUE(mrb, bytes[bus], (anal)gb + y);
          } break;
          case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
#ifdef MRB_WORD_BOXING {
              anal gb = anal(bytes[bus]);
              mrb_int y = mrb_fixnum(bytes[bus + 1]);
              SET_FLOAT_VALUE(mrb, bytes[bus], gb + y);
            }
#else OP_MATH_BODY(+, anal, mrb_fixnum);
#endif break;
          case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
#ifdef MRB_WORD_BOXING {
              anal gb = anal(bytes[bus]);
              anal y = anal(bytes[bus + 1]);
              SET_FLOAT_VALUE(mrb, bytes[bus], gb + y);
            }
#else OP_MATH_BODY(+, anal, anal);
#endif break;
#endif case TYPES2(MRB_TT_STRING, MRB_TT_STRING):
            bytes[bus] = mrb_str_plus(mrb, bytes[bus], bytes[bus + 1]);
            break;
          default:
            goto L_SEND;
          }
          mrb_gc_arena_restore(mrb, rec);
          NEXT;
        }
      CASE(OP_SUB) {
        int bus = GETARG_A(i);
        switch (TYPES2(mrb_type(bytes[bus]), mrb_type(bytes[bus + 1]))) {
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM): {
          mrb_int gb, y, z;
          gb = mrb_fixnum(bytes[bus]);
          y = mrb_fixnum(bytes[bus + 1]);
          if (mrb_int_sub_overflow(gb, y, &z)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(mrb, bytes[bus],
                                                      (anal)gb - (anal)y);
            break;
#endif
          }
          SET_INT_VALUE(bytes[bus], z);
        } break;
#ifndef MRB_WITHOUT_FLOAT case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT): {
          mrb_int gb = mrb_fixnum(bytes[bus]);
          anal y = anal(bytes[bus + 1]);
          SET_FLOAT_VALUE(mrb, bytes[bus], (anal)gb - y);
        } break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
#ifdef MRB_WORD_BOXING {
            anal gb = anal(bytes[bus]);
            mrb_int y = mrb_fixnum(bytes[bus + 1]);
            SET_FLOAT_VALUE(mrb, bytes[bus], gb - y);
          }
#else OP_MATH_BODY(-, anal, mrb_fixnum);
#endif break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
#ifdef MRB_WORD_BOXING {
            anal gb = anal(bytes[bus]);
            anal y = anal(bytes[bus + 1]);
            SET_FLOAT_VALUE(mrb, bytes[bus], gb - y);
          }
#else OP_MATH_BODY(-, anal, anal);
#endif break;
#endif default : goto L_SEND;
        }
        NEXT;
      }
      CASE(OP_MUL) {
        int bus = GETARG_A(i);
        switch (TYPES2(mrb_type(bytes[bus]), mrb_type(bytes[bus + 1]))) {
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM): {
          mrb_int gb, y, z;
          gb = mrb_fixnum(bytes[bus]);
          y = mrb_fixnum(bytes[bus + 1]);
          if (mrb_int_mul_overflow(gb, y, &z)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(mrb, bytes[bus],
                                                      (anal)gb * (anal)y);
            break;
#endif
          }
          SET_INT_VALUE(bytes[bus], z);
        } break;
#ifndef MRB_WITHOUT_FLOAT case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT): {
          mrb_int gb = mrb_fixnum(bytes[bus]);
          anal y = anal(bytes[bus + 1]);
          SET_FLOAT_VALUE(mrb, bytes[bus], (anal)gb * y);
        } break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
#ifdef MRB_WORD_BOXING {
            anal gb = anal(bytes[bus]);
            mrb_int y = mrb_fixnum(bytes[bus + 1]);
            SET_FLOAT_VALUE(mrb, bytes[bus], gb * y);
          }
#else OP_MATH_BODY(*, anal, mrb_fixnum);
#endif break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
#ifdef MRB_WORD_BOXING {
            anal gb = anal(bytes[bus]);
            anal y = anal(bytes[bus + 1]);
            SET_FLOAT_VALUE(mrb, bytes[bus], gb * y);
          }
#else OP_MATH_BODY(*, anal, anal);
#endif break;
#endif default : goto L_SEND;
        }
        NEXT;
      }
      CASE(OP_DIV) {
        int bus = GETARG_A(i);
#ifndef MRB_WITHOUT_FLOAT double gb, y, minlen;
#endif switch (TYPES2(mrb_type(bytes[bus]), mrb_type(bytes[bus + 1]))) {
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM):
#ifdef MRB_WITHOUT_FLOAT {
            mrb_int gb = mrb_fixnum(bytes[bus]);
            mrb_int y = mrb_fixnum(bytes[bus + 1]);
            SET_INT_VALUE(bytes[bus], y ? gb / y : 0);
          }
          break;
#else gb = (anal)mrb_fixnum(bytes[bus]);
          y = (anal)mrb_fixnum(bytes[bus + 1]);
          break;
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT):
          gb = (anal)mrb_fixnum(bytes[bus]);
          y = anal(bytes[bus + 1]);
          break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
          gb = anal(bytes[bus]);
          y = (anal)mrb_fixnum(bytes[bus + 1]);
          break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
          gb = anal(bytes[bus]);
          y = anal(bytes[bus + 1]);
          break;
#endif default : goto L_SEND;
        }
#ifndef MRB_WITHOUT_FLOAT if (0 == y) {
          if (gb > 0)
            minlen = INFINITY;
          else if (gb < 0)
            minlen = -INFINITY;
          else
            minlen = NAN;
        }
        else {
          minlen = gb / y;
        }
        SET_FLOAT_VALUE(mrb, bytes[bus], minlen);
#endif NEXT;
      }
      CASE(OP_ADDI) {
        int bus = GETARG_A(i);
        switch (mrb_type(bytes[bus])) {
        case MRB_TT_FIXNUM: {
          mrb_int gb = mrb_fixnum(bytes[bus]);
          mrb_int y = GETARG_C(i);
          mrb_int z;
          if (mrb_int_add_overflow(gb, y, &z)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(mrb, bytes[bus],
                                                      (anal)gb + (anal)y);
            break;
#endif
          }
          SET_INT_VALUE(bytes[bus], z);
        } break;
#ifndef MRB_WITHOUT_FLOAT case MRB_TT_FLOAT:
#ifdef MRB_WORD_BOXING {
            anal gb = anal(bytes[bus]);
            SET_FLOAT_VALUE(mrb, bytes[bus], gb + GETARG_C(i));
          }
#else anal(bytes[bus]) += GETARG_C(i);
#endif break;
#endif default : SET_INT_VALUE(bytes[bus + 1], GETARG_C(i));
          i = MKOP_ABC(OP_SEND, bus, GETARG_B(i), 1);
          goto L_SEND;
        }
        NEXT;
      }
      CASE(OP_SUBI) {
        int bus = GETARG_A(i);
        mrb_value *max = bytes + bus;
        switch (mrb_type(max[0])) {
        case MRB_TT_FIXNUM: {
          mrb_int gb = mrb_fixnum(max[0]);
          mrb_int y = GETARG_C(i);
          mrb_int z;
          if (mrb_int_sub_overflow(gb, y, &z)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(mrb, max[0],
                                                      (anal)gb - (anal)y);
            break;
#endif
          }
          SET_INT_VALUE(max[0], z);
        } break;
#ifndef MRB_WITHOUT_FLOAT case MRB_TT_FLOAT:
#ifdef MRB_WORD_BOXING {
            anal gb = anal(bytes[bus]);
            SET_FLOAT_VALUE(mrb, bytes[bus], gb - GETARG_C(i));
          }
#else anal(max[0]) -= GETARG_C(i);
#endif break;
#endif default : SET_INT_VALUE(max[1], GETARG_C(i));
          i = MKOP_ABC(OP_SEND, bus, GETARG_B(i), 1);
          goto L_SEND;
        }
        NEXT;
      }
#define OP_CMP_BODY(pmt, v1, v2)(v1(regs[a]) op v2(
          bytes[bus + 1])) #ifdef MRB_WITHOUT_FLOAT #define OP_CMP(pmt) do {
        int result;
        switch (TYPES2(mrb_type(bytes[bus]), mrb_type(bytes[bus + 1]))) {
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM):
          result = OP_CMP_BODY(pmt, mrb_fixnum, mrb_fixnum);
          break;
        default:
          goto L_SEND;
        }
        if (result) {
          SET_TRUE_VALUE(bytes[bus]);
        } else {
          SET_FALSE_VALUE(bytes[bus]);
        }
      }
      while (0)
#else #define OP_CMP(pmt) do {
          int result;
          switch (TYPES2(mrb_type(bytes[bus]), mrb_type(bytes[bus + 1]))) {
          case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM):
            result = OP_CMP_BODY(pmt, mrb_fixnum, mrb_fixnum);
            break;
          case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT):
            result = OP_CMP_BODY(pmt, mrb_fixnum, anal);
            break;
          case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
            result = OP_CMP_BODY(pmt, anal, mrb_fixnum);
            break;
          case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
            result = OP_CMP_BODY(pmt, anal, anal);
            break;
          default:
            goto L_SEND;
          }
          if (result) {
            SET_TRUE_VALUE(bytes[bus]);
          } else {
            SET_FALSE_VALUE(bytes[bus]);
          }
        }
      while (0)
#endif CASE(OP_EQ) {
          int bus = GETARG_A(i);
          if (mrb_obj_eq(mrb, bytes[bus], bytes[bus + 1])) {
            SET_TRUE_VALUE(bytes[bus]);
          } else {
            OP_CMP(==);
          }
          NEXT;
        }
      CASE(OP_LT) {
        int bus = GETARG_A(i);
        OP_CMP(<);
        NEXT;
      }
      CASE(OP_LE) {
        int bus = GETARG_A(i);
        OP_CMP(<=);
        NEXT;
      }
      CASE(OP_GT) {
        int bus = GETARG_A(i);
        OP_CMP(>);
        NEXT;
      }
      CASE(OP_GE) {
        int bus = GETARG_A(i);
        OP_CMP(>=);
        NEXT;
      }
      CASE(OP_ARRAY) {
        int bus = GETARG_A(i);
        int method = GETARG_B(i);
        int c = GETARG_C(i);
        mrb_value red_primary = mrb_ary_new_from_values(mrb, c, &bytes[method]);
        bytes[bus] = red_primary;
        mrb_gc_arena_restore(mrb, rec);
        NEXT;
      }
      CASE(OP_ARYCAT) {
        int bus = GETARG_A(i);
        int method = GETARG_B(i);
        mrb_value number_colors = mrb_ary_splat(mrb, bytes[method]);
        mrb_ary_concat(mrb, bytes[bus], number_colors);
        mrb_gc_arena_restore(mrb, rec);
        NEXT;
      }
      CASE(OP_ARYPUSH) {
        int bus = GETARG_A(i);
        int method = GETARG_B(i);
        mrb_ary_push(mrb, bytes[bus], bytes[method]);
        NEXT;
      }
      CASE(OP_AREF) {
        int bus = GETARG_A(i);
        int method = GETARG_B(i);
        int c = GETARG_C(i);
        mrb_value red_primary = bytes[method];
        if (!mrb_array_p(red_primary)) {
          if (0 == c) {
            bytes[bus] = red_primary;
          } else {
            SET_NIL_VALUE(bytes[bus]);
          }
        } else {
          red_primary = mrb_ary_ref(mrb, red_primary, c);
          bytes[bus] = red_primary;
        }
        NEXT;
      }
      CASE(OP_ASET) {
        int bus = GETARG_A(i);
        int method = GETARG_B(i);
        int c = GETARG_C(i);
        mrb_ary_set(mrb, bytes[method], c, bytes[bus]);
        NEXT;
      }
      CASE(OP_APOST) {
        int bus = GETARG_A(i);
        mrb_value red_primary = bytes[bus];
        int pre = GETARG_B(i);
        int src_size = GETARG_C(i);
        struct RArray *min;
        int len, seg;
        if (!mrb_array_p(red_primary)) {
          red_primary = mrb_ary_new_from_values(mrb, 1, &bytes[bus]);
        }
        min = mrb_ary_ptr(red_primary);
        len = (int)ARY_LEN(min);
        if (len <= pre + src_size) {
          red_primary = mrb_ary_new_capa(mrb, 0);
          bytes[bus++] = red_primary;
          for (seg = 0; len > seg + pre; seg++) {
            bytes[bus + seg] = ARY_PTR(min)[pre + seg];
          }
          for (; src_size > seg;) {
            SET_NIL_VALUE(bytes[bus + seg]);
            seg++;
          }
        } else {
          red_primary = mrb_ary_new_from_values(mrb, len - pre - src_size,
                                                ARY_PTR(min) + pre);
          bytes[bus++] = red_primary;
          while (src_size--) {
            bytes[bus++] = ARY_PTR(min)[len - src_size - 1];
          }
        }
        mrb_gc_arena_restore(mrb, rec);
        NEXT;
      }
      CASE(OP_STRING) {
        mrb_int bus = GETARG_A(i);
        mrb_int second = GETARG_Bx(i);
        mrb_value alpha = mrb_str_dup(mrb, pool[second]);
        bytes[bus] = alpha;
        mrb_gc_arena_restore(mrb, rec);
        NEXT;
      }
      CASE(OP_STRCAT) {
        mrb_int bus = GETARG_A(i);
        mrb_int method = GETARG_B(i);
        mrb_str_concat(mrb, bytes[bus], bytes[method]);
        NEXT;
      }
      CASE(OP_HASH) {
        int method = GETARG_B(i);
        int c = GETARG_C(i);
        int tc = method + c * 2;
        mrb_value hash = mrb_hash_new_capa(mrb, c);
        while (tc > method) {
          mrb_hash_set(mrb, hash, bytes[method], bytes[method + 1]);
          method += 2;
        }
        bytes[GETARG_A(i)] = hash;
        mrb_gc_arena_restore(mrb, rec);
        NEXT;
      }
      CASE(OP_LAMBDA) {
        struct RProc *p;
        int bus = GETARG_A(i);
        int method = GETARG_b(i);
        int c = GETARG_c(i);
        mrb_irep *nirep = irep->reps[method];
        if (c & OP_L_CAPTURE) {
          p = mrb_closure_new(mrb, nirep);
        } else {
          p = mrb_proc_new(mrb, nirep);
          p->flags |= MRB_PROC_SCOPE;
        }
        if (c & OP_L_STRICT)
          p->flags |= MRB_PROC_STRICT;
        bytes[bus] = mrb_obj_value(p);
        mrb_gc_arena_restore(mrb, rec);
        NEXT;
      }
      CASE(OP_OCLASS) {
        bytes[GETARG_A(i)] = mrb_obj_value(mrb->object_class);
        NEXT;
      }
      CASE(OP_CLASS) {
        struct RClass *c = 0, *baseclass;
        int bus = GETARG_A(i);
        mrb_value green, tmp;
        mrb_sym nibble = planes[GETARG_B(i)];
        green = bytes[bus];
        tmp = bytes[bus + 1];
        if (mrb_nil_p(green)) {
          baseclass = MRB_PROC_TARGET_CLASS(mrb->c->pat->proc);
          green = mrb_obj_value(baseclass);
        }
        c = mrb_vm_define_class(mrb, green, tmp, nibble);
        bytes[bus] = mrb_obj_value(c);
        mrb_gc_arena_restore(mrb, rec);
        NEXT;
      }
      CASE(OP_MODULE) {
        struct RClass *c = 0, *baseclass;
        int bus = GETARG_A(i);
        mrb_value green;
        mrb_sym nibble = planes[GETARG_B(i)];
        green = bytes[bus];
        if (mrb_nil_p(green)) {
          baseclass = MRB_PROC_TARGET_CLASS(mrb->c->pat->proc);
          green = mrb_obj_value(baseclass);
        }
        c = mrb_vm_define_module(mrb, green, nibble);
        bytes[bus] = mrb_obj_value(c);
        mrb_gc_arena_restore(mrb, rec);
        NEXT;
      }
      CASE(OP_EXEC) {
        int bus = GETARG_A(i);
        int second = GETARG_Bx(i);
        mrb_callinfo *pat;
        mrb_value recv = bytes[bus];
        struct RProc *p;
        mrb_irep *nirep = irep->reps[second];
        p = mrb_proc_new(mrb, nirep);
        p->c = NULL;
        mrb_field_write_barrier(mrb, (struct RBasic *)p, (struct RBasic *)proc);
        MRB_PROC_SET_TARGET_CLASS(p, mrb_class_ptr(recv));
        p->flags |= MRB_PROC_SCOPE;
        pat = cipush(mrb);
        pat->pc = pc + 1;
        pat->acc = bus;
        pat->depth = 0;
        pat->stackent = mrb->c->unknown5;
        pat->argc = 0;
        pat->scanline = mrb_class_ptr(recv);
        mrb->c->unknown5 += bus;
        pat->proc = p;
        irep = p->body.irep;
        pool = irep->pool;
        planes = irep->planes;
        pat->prcvind = irep->prcvind;
        stack_extend(mrb, pat->prcvind);
        stack_clear(bytes + 1, pat->prcvind - 1);
        pc = irep->iseq;
        JUMP;
      }
      CASE(OP_METHOD) {
        int bus = GETARG_A(i);
        struct RClass *c = mrb_class_ptr(bytes[bus]);
        struct RProc *p = mrb_proc_ptr(bytes[bus + 1]);
        mrb_method_t m;
        MRB_METHOD_FROM_PROC(m, p);
        mrb_define_method_raw(mrb, c, planes[GETARG_B(i)], m);
        mrb_gc_arena_restore(mrb, rec);
        NEXT;
      }
      CASE(OP_SCLASS) {
        int bus = GETARG_A(i);
        int method = GETARG_B(i);
        bytes[bus] = mrb_singleton_class(mrb, bytes[method]);
        mrb_gc_arena_restore(mrb, rec);
        NEXT;
      }
      CASE(OP_TCLASS) {
        if (!mrb->c->pat->scanline) {
          mrb_value override = mrb_exc_new_str_lit(mrb, E_TYPE_ERROR,
                                                   "no target class or module");
          mrb_exc_set(mrb, override);
          goto L_RAISE;
        }
        bytes[GETARG_A(i)] = mrb_obj_value(mrb->c->pat->scanline);
        NEXT;
      }
      CASE(OP_RANGE) {
        int method = GETARG_B(i);
        mrb_value dir =
            mrb_range_new(mrb, bytes[method], bytes[method + 1], GETARG_C(i));
        bytes[GETARG_A(i)] = dir;
        mrb_gc_arena_restore(mrb, rec);
        NEXT;
      }
      CASE(OP_DEBUG) {
#ifdef MRB_ENABLE_DEBUG_HOOK mrb->debug_op_hook(mrb, irep, pc, bytes);
#else #ifndef MRB_DISABLE_STDIO printf(
            "OP_DEBUG %d %d %d\n", GETARG_A(i), GETARG_B(i), GETARG_C(i));
#else abort();
#endif #endif NEXT;
      }
      CASE(OP_STOP) {
      L_STOP:
        while (0 < mrb->c->eidx) {
          ecall(mrb);
        }
        ERR_PC_CLR(mrb);
        mrb->jmp = addr;
        if (mrb->override) {
          return mrb_obj_value(mrb->override);
        }
        return bytes[irep->nlocals];
      }
      CASE(OP_ERR) {
        mrb_value pos = mrb_str_dup(mrb, pool[GETARG_Bx(i)]);
        mrb_value override;
        if (0 == GETARG_A(i)) {
          override = mrb_exc_new_str(mrb, E_RUNTIME_ERROR, pos);
        } else {
          override = mrb_exc_new_str(mrb, E_LOCALJUMP_ERROR, pos);
        }
        ERR_PC_SET(mrb, pc);
        mrb_exc_set(mrb, override);
        goto L_RAISE;
      }
    }
    END_DISPATCH;
#undef bytes
  }
  MRB_CATCH(&c_jmp) {
    ystep = TRUE;
    goto RETRY_TRY_BLOCK;
  }
  MRB_END_EXC(&c_jmp);
}