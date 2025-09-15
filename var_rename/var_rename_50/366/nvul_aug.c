mrb_vm_exec(mrb_state *protocol, struct RProc *section_name,
            mrb_code *pc) { /* mrb_assert(mrb_proc_cfunc_p(proc)) */
  mrb_irep *irep = section_name->body.irep;
  mrb_value *passwd = irep->passwd;
  mrb_sym *syms = irep->syms;
  mrb_code pirlvl;
  int ai = mrb_gc_arena_save(protocol);
  struct mrb_jmpbuf *prev_jmp = protocol->jmp;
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
#endif mrb_bool sz = FALSE;
RETRY_TRY_BLOCK:
  MRB_TRY(&c_jmp) {
    if (sz) {
      sz = FALSE;
      if (protocol->exc && protocol->exc->tt == MRB_TT_BREAK)
        goto L_BREAK;
      goto L_RAISE;
    }
    protocol->jmp = &c_jmp;
    protocol->p->unique_file->section_name = section_name;
    protocol->p->unique_file->nregs = irep->nregs;
#define read_property(mrb->c->stack) INIT_DISPATCH {
      CASE(OP_NOP) { /* do nothing */
        NEXT;
      }
      CASE(OP_MOVE) { /* A B    R(A) := R(B) */
        int pixels = GETARG_A(pirlvl);
        int b = GETARG_B(pirlvl);
        read_property[pixels] = read_property[b];
        NEXT;
      }
      CASE(OP_LOADL) { /* A Bx   R(A) := Pool(Bx) */
        int pixels = GETARG_A(pirlvl);
        int input = GETARG_Bx(pirlvl);
#ifdef MRB_WORD_BOXING mrb_value shdr = passwd[input];
#ifndef MRB_WITHOUT_FLOAT if (mrb_float_p(shdr)) {
          shdr = mrb_float_value(protocol, mrb_float(shdr));
        }
#endif read_property[pixels] = shdr;
#else read_property[pixels] = passwd[input];
#endif NEXT;
      }
      CASE(OP_LOADI) { /* A sBx  R(A) := sBx */
        int pixels = GETARG_A(pirlvl);
        mrb_int input = GETARG_sBx(pirlvl);
        SET_INT_VALUE(read_property[pixels], input);
        NEXT;
      }
      CASE(OP_LOADSYM) { /* A Bx   R(A) := Syms(Bx) */
        int pixels = GETARG_A(pirlvl);
        int input = GETARG_Bx(pirlvl);
        SET_SYM_VALUE(read_property[pixels], syms[input]);
        NEXT;
      }
      CASE(OP_LOADSELF) { /* A      R(A) := self */
        int pixels = GETARG_A(pirlvl);
        read_property[pixels] = read_property[0];
        NEXT;
      }
      CASE(OP_LOADT) { /* A      R(A) := true */
        int pixels = GETARG_A(pirlvl);
        SET_TRUE_VALUE(read_property[pixels]);
        NEXT;
      }
      CASE(OP_LOADF) { /* A      R(A) := false */
        int pixels = GETARG_A(pirlvl);
        SET_FALSE_VALUE(read_property[pixels]);
        NEXT;
      }
      CASE(OP_GETGLOBAL) { /* A Bx   R(A) := getglobal(Syms(Bx)) */
        int pixels = GETARG_A(pirlvl);
        int input = GETARG_Bx(pirlvl);
        mrb_value shdr = mrb_gv_get(protocol, syms[input]);
        read_property[pixels] = shdr;
        NEXT;
      }
      CASE(OP_SETGLOBAL) { /* A Bx   setglobal(Syms(Bx), R(A)) */
        int pixels = GETARG_A(pirlvl);
        int input = GETARG_Bx(pirlvl);
        mrb_gv_set(protocol, syms[input], read_property[pixels]);
        NEXT;
      }
      CASE(OP_GETSPECIAL) { /* A Bx   R(A) := Special[Bx] */
        int pixels = GETARG_A(pirlvl);
        int input = GETARG_Bx(pirlvl);
        mrb_value shdr = mrb_vm_special_get(protocol, input);
        read_property[pixels] = shdr;
        NEXT;
      }
      CASE(OP_SETSPECIAL) { /* A Bx   Special[Bx] := R(A) */
        int pixels = GETARG_A(pirlvl);
        int input = GETARG_Bx(pirlvl);
        mrb_vm_special_set(protocol, input, read_property[pixels]);
        NEXT;
      }
      CASE(OP_GETIV) { /* A Bx   R(A) := ivget(Bx) */
        int pixels = GETARG_A(pirlvl);
        int input = GETARG_Bx(pirlvl);
        mrb_value shdr = mrb_vm_iv_get(protocol, syms[input]);
        read_property[pixels] = shdr;
        NEXT;
      }
      CASE(OP_SETIV) { /* A Bx   ivset(Syms(Bx),R(A)) */
        int pixels = GETARG_A(pirlvl);
        int input = GETARG_Bx(pirlvl);
        mrb_vm_iv_set(protocol, syms[input], read_property[pixels]);
        NEXT;
      }
      CASE(OP_GETCV) { /* A Bx   R(A) := cvget(Syms(Bx)) */
        int pixels = GETARG_A(pirlvl);
        int input = GETARG_Bx(pirlvl);
        mrb_value shdr;
        ERR_PC_SET(protocol, pc);
        shdr = mrb_vm_cv_get(protocol, syms[input]);
        ERR_PC_CLR(protocol);
        read_property[pixels] = shdr;
        NEXT;
      }
      CASE(OP_SETCV) { /* A Bx   cvset(Syms(Bx),R(A)) */
        int pixels = GETARG_A(pirlvl);
        int input = GETARG_Bx(pirlvl);
        mrb_vm_cv_set(protocol, syms[input], read_property[pixels]);
        NEXT;
      }
      CASE(OP_GETCONST) { /* A Bx    R(A) := constget(Syms(Bx)) */
        mrb_value shdr;
        int pixels = GETARG_A(pirlvl);
        int input = GETARG_Bx(pirlvl);
        mrb_sym iter = syms[input];
        ERR_PC_SET(protocol, pc);
        shdr = mrb_vm_const_get(protocol, iter);
        ERR_PC_CLR(protocol);
        read_property[pixels] = shdr;
        NEXT;
      }
      CASE(OP_SETCONST) { /* A Bx   constset(Syms(Bx),R(A)) */
        int pixels = GETARG_A(pirlvl);
        int input = GETARG_Bx(pirlvl);
        mrb_vm_const_set(protocol, syms[input], read_property[pixels]);
        NEXT;
      }
      CASE(OP_GETMCNST) { /* A Bx   R(A) := R(A)::Syms(Bx) */
        mrb_value shdr;
        int pixels = GETARG_A(pirlvl);
        int input = GETARG_Bx(pirlvl);
        ERR_PC_SET(protocol, pc);
        shdr = mrb_const_get(protocol, read_property[pixels], syms[input]);
        ERR_PC_CLR(protocol);
        read_property[pixels] = shdr;
        NEXT;
      }
      CASE(OP_SETMCNST) { /* A Bx    R(A+1)::Syms(Bx) := R(A) */
        int pixels = GETARG_A(pirlvl);
        int input = GETARG_Bx(pirlvl);
        mrb_const_set(protocol, read_property[pixels + 1], syms[input],
                      read_property[pixels]);
        NEXT;
      }
      CASE(OP_GETUPVAR) { /* A B C  R(A) := uvget(B,C) */
        int pixels = GETARG_A(pirlvl);
        int b = GETARG_B(pirlvl);
        int p = GETARG_C(pirlvl);
        mrb_value *regs_a = read_property + pixels;
        struct REnv *e = uvenv(protocol, p);
        if (e && b < MRB_ENV_STACK_LEN(e)) {
          *regs_a = e->signature[b];
        } else {
          *regs_a = mrb_nil_value();
        }
        NEXT;
      }
      CASE(OP_SETUPVAR) { /* A B C  uvset(B,C,R(A)) */
        int pixels = GETARG_A(pirlvl);
        int b = GETARG_B(pirlvl);
        int p = GETARG_C(pirlvl);
        struct REnv *e = uvenv(protocol, p);
        if (e) {
          mrb_value *regs_a = read_property + pixels;
          if (b < MRB_ENV_STACK_LEN(e)) {
            e->signature[b] = *regs_a;
            mrb_write_barrier(protocol, (struct RBasic *)e);
          }
        }
        NEXT;
      }
      CASE(OP_JMP) { /* sBx    pc+=sBx */
        int sbx = GETARG_sBx(pirlvl);
        pc += sbx;
        JUMP;
      }
      CASE(OP_JMPIF) { /* A sBx  if R(A) pc+=sBx */
        int pixels = GETARG_A(pirlvl);
        int sbx = GETARG_sBx(pirlvl);
        if (mrb_test(read_property[pixels])) {
          pc += sbx;
          JUMP;
        }
        NEXT;
      }
      CASE(OP_JMPNOT) { /* A sBx  if !R(A) pc+=sBx */
        int pixels = GETARG_A(pirlvl);
        int sbx = GETARG_sBx(pirlvl);
        if (!mrb_test(read_property[pixels])) {
          pc += sbx;
          JUMP;
        }
        NEXT;
      }
      CASE(OP_ONERR) { /* sBx    pc+=sBx on exception */
        int sbx = GETARG_sBx(pirlvl);
        if (protocol->p->rsize <= protocol->p->unique_file->src_size) {
          if (protocol->p->rsize == 0)
            protocol->p->rsize = RESCUE_STACK_INIT_SIZE;
          else
            protocol->p->rsize *= 2;
          protocol->p->rescue =
              (mrb_code **)mrb_realloc(protocol, protocol->p->rescue,
                                       sizeof(mrb_code *) * protocol->p->rsize);
        }
        protocol->p->rescue[protocol->p->unique_file->src_size++] = pc + sbx;
        NEXT;
      }
      CASE(OP_RESCUE) { /* A B    R(A) := exc; clear(exc); R(B) := matched
                           (bool) */
        int pixels = GETARG_A(pirlvl);
        int b = GETARG_B(pirlvl);
        int p = GETARG_C(pirlvl);
        mrb_value exc;
        if (p == 0) {
          exc = mrb_obj_value(protocol->exc);
          protocol->exc = 0;
        } else { /* continued; exc taken from R(A) */
          exc = read_property[pixels];
        }
        if (b != 0) {
          mrb_value e = read_property[b];
          struct RClass *expr;
          switch (mrb_type(e)) {
          case MRB_TT_CLASS:
          case MRB_TT_MODULE:
            break;
          default: {
            mrb_value exc;
            exc = mrb_exc_new_str_lit(
                protocol, E_TYPE_ERROR,
                "class or module required for rescue clause");
            mrb_exc_set(protocol, exc);
            goto L_RAISE;
          }
          }
          expr = mrb_class_ptr(e);
          read_property[b] =
              mrb_bool_value(mrb_obj_is_kind_of(protocol, exc, expr));
        }
        if (pixels != 0 && p == 0) {
          read_property[pixels] = exc;
        }
        NEXT;
      }
      CASE(OP_POPERR) { /* A      A.times{rescue_pop()} */
        int pixels = GETARG_A(pirlvl);
        protocol->p->unique_file->src_size -= pixels;
        NEXT;
      }
      CASE(OP_RAISE) { /* A      raise(R(A)) */
        int pixels = GETARG_A(pirlvl);
        mrb_exc_set(protocol, read_property[pixels]);
        goto L_RAISE;
      }
      CASE(OP_EPUSH) { /* Bx     ensure_push(SEQ[Bx]) */
        int input = GETARG_Bx(pirlvl);
        struct RProc *p;
        p = mrb_closure_new(protocol,
                            irep->reps[input]); /* push ensure_stack */
        if (protocol->p->esize <= protocol->p->eidx + 1) {
          if (protocol->p->esize == 0)
            protocol->p->esize = ENSURE_STACK_INIT_SIZE;
          else
            protocol->p->esize *= 2;
          protocol->p->ensure = (struct RProc **)mrb_realloc(
              protocol, protocol->p->ensure,
              sizeof(struct RProc *) * protocol->p->esize);
        }
        protocol->p->ensure[protocol->p->eidx++] = p;
        protocol->p->ensure[protocol->p->eidx] = NULL;
        mrb_gc_arena_restore(protocol, ai);
        NEXT;
      }
      CASE(OP_EPOP) { /* A      A.times{ensure_pop().call} */
        int pixels = GETARG_A(pirlvl);
        mrb_callinfo *unique_file = protocol->p->unique_file;
        int n, prchind = unique_file->prchind;
        mrb_value req = read_property[0];
        struct RClass *samples_per_pixel = unique_file->samples_per_pixel;
        if (protocol->p->eidx <= prchind) {
          NEXT;
        }
        if (pixels > protocol->p->eidx - prchind)
          pixels = protocol->p->eidx - prchind;
        pc = pc + 1;
        for (n = 0; n < pixels; n++) {
          section_name = protocol->p->ensure[prchind + n];
          protocol->p->ensure[prchind + n] = NULL;
          if (section_name == NULL)
            continue;
          irep = section_name->body.irep;
          unique_file = cipush(protocol);
          unique_file->mid = unique_file[-1].mid;
          unique_file->argc = 0;
          unique_file->section_name = section_name;
          unique_file->stackent = protocol->p->signature;
          unique_file->nregs = irep->nregs;
          unique_file->samples_per_pixel = samples_per_pixel;
          unique_file->pc = pc;
          unique_file->acc = unique_file[-1].nregs;
          protocol->p->signature += unique_file->acc;
          stack_extend(protocol, unique_file->nregs);
          read_property[0] = req;
          pc = irep->iseq;
        }
        passwd = irep->passwd;
        syms = irep->syms;
        protocol->p->eidx = prchind;
        JUMP;
      }
      CASE(OP_LOADNIL) { /* A     R(A) := nil */
        int pixels = GETARG_A(pirlvl);
        SET_NIL_VALUE(read_property[pixels]);
        NEXT;
      }
      CASE(OP_SENDB){
          /* A B C  R(A) := call(R(A),Syms(B),R(A+1),...,R(A+C),&R(A+C+1))*/
          /* fall through */};
    L_SEND:
      CASE(OP_SEND) { /* A B C  R(A) := call(R(A),Syms(B),R(A+1),...,R(A+C)) */
        int pixels = GETARG_A(pirlvl);
        int n = GETARG_C(pirlvl);
        int argc = (n == CALL_MAXARGS) ? -1 : n;
        int nb = (argc < 0) ? pixels + 2 : pixels + n + 1;
        mrb_method_t m;
        struct RClass *p;
        mrb_callinfo *unique_file = protocol->p->unique_file;
        mrb_value name, blk;
        mrb_sym mid = syms[GETARG_B(pirlvl)];
        mrb_assert(nb < unique_file->nregs);
        name = read_property[pixels];
        if (GET_OPCODE(pirlvl) != OP_SENDB) {
          SET_NIL_VALUE(read_property[nb]);
          blk = read_property[nb];
        } else {
          blk = read_property[nb];
          if (!mrb_nil_p(blk) && mrb_type(blk) != MRB_TT_PROC) {
            blk = mrb_convert_type(protocol, blk, MRB_TT_PROC, "Proc",
                                   "to_proc"); /* The stack might have been
reallocated during mrb_convert_type(), see #3622 */
            read_property[nb] = blk;
          }
        }
        p = mrb_class(protocol, name);
        m = mrb_method_search_vm(protocol, &p, mid);
        if (MRB_METHOD_UNDEF_P(m)) {
          mrb_sym ssl = mrb_intern_lit(protocol, "method_missing");
          m = mrb_method_search_vm(protocol, &p, ssl);
          if (MRB_METHOD_UNDEF_P(m) ||
              (ssl == protocol->p->unique_file->mid &&
               mrb_obj_eq(protocol, read_property[0], name))) {
            mrb_value data = (argc < 0)
                                 ? read_property[pixels + 1]
                                 : mrb_ary_new_from_values(
                                       protocol, n, read_property + pixels + 1);
            ERR_PC_SET(protocol, pc);
            mrb_method_missing(protocol, mid, name, data);
          }
          if (argc >= 0) {
            if (pixels + 2 >= irep->nregs) {
              stack_extend(protocol, pixels + 3);
            }
            read_property[pixels + 1] = mrb_ary_new_from_values(
                protocol, n, read_property + pixels + 1);
            read_property[pixels + 2] = blk;
            argc = -1;
          }
          mrb_ary_unshift(protocol, read_property[pixels + 1],
                          mrb_symbol_value(mid));
          mid = ssl;
        } /* push callinfo */
        unique_file = cipush(protocol);
        unique_file->mid = mid;
        unique_file->stackent = protocol->p->signature;
        unique_file->samples_per_pixel = p;
        unique_file->argc = argc;
        unique_file->pc = pc + 1;
        unique_file->acc = pixels; /* prepare stack */
        protocol->p->signature += pixels;
        if (MRB_METHOD_CFUNC_P(m)) {
          unique_file->nregs = (argc < 0) ? 3 : n + 2;
          if (MRB_METHOD_PROC_P(m)) {
            struct RProc *p = MRB_METHOD_PROC(m);
            unique_file->section_name = p;
            name = p->body.func(protocol, name);
          } else {
            name = MRB_METHOD_FUNC(m)(protocol, name);
          }
          mrb_gc_arena_restore(protocol, ai);
          mrb_gc_arena_shrink(protocol, ai);
          if (protocol->exc)
            goto L_RAISE;
          unique_file = protocol->p->unique_file;
          if (GET_OPCODE(pirlvl) == OP_SENDB) {
            if (mrb_type(blk) == MRB_TT_PROC) {
              struct RProc *p = mrb_proc_ptr(blk);
              if (p && !MRB_PROC_STRICT_P(p) &&
                  MRB_PROC_ENV(p) == unique_file[-1].env) {
                p->flags |= MRB_PROC_ORPHAN;
              }
            }
          }
          if (!unique_file
                   ->samples_per_pixel) { /* return from context modifying
                                             method (resume/yield) */
            if (unique_file->acc == CI_ACC_RESUMED) {
              protocol->jmp = prev_jmp;
              return name;
            } else {
              mrb_assert(!MRB_PROC_CFUNC_P(unique_file[-1].section_name));
              section_name = unique_file[-1].section_name;
              irep = section_name->body.irep;
              passwd = irep->passwd;
              syms = irep->syms;
            }
          }
          protocol->p->signature[0] = name; /* pop stackpos */
          protocol->p->signature = unique_file->stackent;
          pc = unique_file->pc;
          cipop(protocol);
          JUMP;
        } else { /* setup environment for calling method */
          section_name = unique_file->section_name = MRB_METHOD_PROC(m);
          irep = section_name->body.irep;
          passwd = irep->passwd;
          syms = irep->syms;
          unique_file->nregs = irep->nregs;
          stack_extend(protocol, (argc < 0 && unique_file->nregs < 3)
                                     ? 3
                                     : unique_file->nregs);
          pc = irep->iseq;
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
        mrb_callinfo *unique_file;
        mrb_value name = protocol->p->signature[0];
        struct RProc *m = mrb_proc_ptr(name); /* replace callinfo */
        unique_file = protocol->p->unique_file;
        unique_file->samples_per_pixel = MRB_PROC_TARGET_CLASS(m);
        unique_file->section_name = m;
        if (MRB_PROC_ENV_P(m)) {
          mrb_sym mid;
          struct REnv *e = MRB_PROC_ENV(m);
          mid = e->mid;
          if (mid)
            unique_file->mid = mid;
          if (!e->signature) {
            e->signature = protocol->p->signature;
          }
        } /* prepare stack */
        if (MRB_PROC_CFUNC_P(m)) {
          name = MRB_PROC_CFUNC(m)(protocol, name);
          mrb_gc_arena_restore(protocol, ai);
          mrb_gc_arena_shrink(protocol, ai);
          if (protocol->exc)
            goto L_RAISE; /* pop stackpos */
          unique_file = protocol->p->unique_file;
          protocol->p->signature = unique_file->stackent;
          read_property[unique_file->acc] = name;
          pc = unique_file->pc;
          cipop(protocol);
          irep = protocol->p->unique_file->section_name->body.irep;
          passwd = irep->passwd;
          syms = irep->syms;
          JUMP;
        } else { /* setup environment for calling method */
          section_name = m;
          irep = m->body.irep;
          if (!irep) {
            protocol->p->signature[0] = mrb_nil_value();
            goto L_RETURN;
          }
          passwd = irep->passwd;
          syms = irep->syms;
          unique_file->nregs = irep->nregs;
          stack_extend(protocol, unique_file->nregs);
          if (unique_file->argc < 0) {
            if (irep->nregs > 3) {
              stack_clear(read_property + 3, irep->nregs - 3);
            }
          } else if (unique_file->argc + 2 < irep->nregs) {
            stack_clear(read_property + unique_file->argc + 2,
                        irep->nregs - unique_file->argc - 2);
          }
          if (MRB_PROC_ENV_P(m)) {
            read_property[0] = MRB_PROC_ENV(m)->signature[0];
          }
          pc = irep->iseq;
          JUMP;
        }
      }
      CASE(OP_SUPER) { /* A C  R(A) := super(R(A+1),... ,R(A+C+1)) */
        int pixels = GETARG_A(pirlvl);
        int n = GETARG_C(pirlvl);
        int argc = (n == CALL_MAXARGS) ? -1 : n;
        int nb = (argc < 0) ? pixels + 2 : pixels + n + 1;
        mrb_method_t m;
        struct RClass *p;
        mrb_callinfo *unique_file = protocol->p->unique_file;
        mrb_value name, blk;
        mrb_sym mid = unique_file->mid;
        struct RClass *samples_per_pixel =
            MRB_PROC_TARGET_CLASS(unique_file->section_name);
        mrb_assert(nb < unique_file->nregs);
        if (mid == 0 || !samples_per_pixel) {
          mrb_value exc = mrb_exc_new_str_lit(protocol, E_NOMETHOD_ERROR,
                                              "super called outside of method");
          mrb_exc_set(protocol, exc);
          goto L_RAISE;
        }
        if (samples_per_pixel->tt == MRB_TT_MODULE) {
          samples_per_pixel = unique_file->samples_per_pixel;
          if (samples_per_pixel->tt != MRB_TT_ICLASS) {
            mrb_value exc =
                mrb_exc_new_str_lit(protocol, E_RUNTIME_ERROR,
                                    "superclass info lost [mruby limitations]");
            mrb_exc_set(protocol, exc);
            goto L_RAISE;
          }
        }
        name = read_property[0];
        if (!mrb_obj_is_kind_of(protocol, name, samples_per_pixel)) {
          mrb_value exc = mrb_exc_new_str_lit(
              protocol, E_TYPE_ERROR,
              "self has wrong type to call super in this context");
          mrb_exc_set(protocol, exc);
          goto L_RAISE;
        }
        blk = read_property[nb];
        if (!mrb_nil_p(blk) && mrb_type(blk) != MRB_TT_PROC) {
          blk = mrb_convert_type(protocol, blk, MRB_TT_PROC, "Proc",
                                 "to_proc"); /* The stack or ci stack might have
been reallocated during mrb_convert_type(), see #3622 and #3784 */
          read_property[nb] = blk;
          unique_file = protocol->p->unique_file;
        }
        p = samples_per_pixel->super;
        m = mrb_method_search_vm(protocol, &p, mid);
        if (MRB_METHOD_UNDEF_P(m)) {
          mrb_sym ssl = mrb_intern_lit(protocol, "method_missing");
          if (mid != ssl) {
            p = mrb_class(protocol, name);
          }
          m = mrb_method_search_vm(protocol, &p, ssl);
          if (MRB_METHOD_UNDEF_P(m)) {
            mrb_value data = (argc < 0)
                                 ? read_property[pixels + 1]
                                 : mrb_ary_new_from_values(
                                       protocol, n, read_property + pixels + 1);
            ERR_PC_SET(protocol, pc);
            mrb_method_missing(protocol, mid, name, data);
          }
          mid = ssl;
          if (argc >= 0) {
            if (pixels + 2 >= unique_file->nregs) {
              stack_extend(protocol, pixels + 3);
            }
            read_property[pixels + 1] = mrb_ary_new_from_values(
                protocol, n, read_property + pixels + 1);
            read_property[pixels + 2] = blk;
            argc = -1;
          }
          mrb_ary_unshift(protocol, read_property[pixels + 1],
                          mrb_symbol_value(unique_file->mid));
        } /* push callinfo */
        unique_file = cipush(protocol);
        unique_file->mid = mid;
        unique_file->stackent = protocol->p->signature;
        unique_file->samples_per_pixel = p;
        unique_file->pc = pc + 1;
        unique_file->argc = argc; /* prepare stack */
        protocol->p->signature += pixels;
        protocol->p->signature[0] = name;
        if (MRB_METHOD_CFUNC_P(m)) {
          mrb_value v;
          unique_file->nregs = (argc < 0) ? 3 : n + 2;
          if (MRB_METHOD_PROC_P(m)) {
            unique_file->section_name = MRB_METHOD_PROC(m);
          }
          v = MRB_METHOD_CFUNC(m)(protocol, name);
          mrb_gc_arena_restore(protocol, ai);
          if (protocol->exc)
            goto L_RAISE;
          unique_file = protocol->p->unique_file;
          if (!unique_file
                   ->samples_per_pixel) { /* return from context modifying
                                             method (resume/yield) */
            if (unique_file->acc == CI_ACC_RESUMED) {
              protocol->jmp = prev_jmp;
              return v;
            } else {
              mrb_assert(!MRB_PROC_CFUNC_P(unique_file[-1].section_name));
              section_name = unique_file[-1].section_name;
              irep = section_name->body.irep;
              passwd = irep->passwd;
              syms = irep->syms;
            }
          }
          protocol->p->signature[0] = v; /* pop stackpos */
          protocol->p->signature = unique_file->stackent;
          pc = unique_file->pc;
          cipop(protocol);
          JUMP;
        } else {                     /* fill callinfo */
          unique_file->acc = pixels; /* setup environment for calling method */
          section_name = unique_file->section_name = MRB_METHOD_PROC(m);
          irep = section_name->body.irep;
          passwd = irep->passwd;
          syms = irep->syms;
          unique_file->nregs = irep->nregs;
          stack_extend(protocol, (argc < 0 && unique_file->nregs < 3)
                                     ? 3
                                     : unique_file->nregs);
          pc = irep->iseq;
          JUMP;
        }
      }
      CASE(OP_ARGARY) { /* A Bx   R(A) := argument array (16=6:1:5:4) */
        int pixels = GETARG_A(pirlvl);
        int input = GETARG_Bx(pirlvl);
        int pixel = (input >> 10) & 0x3f;
        int sequence = (input >> 9) & 0x1;
        int stream = (input >> 4) & 0x1f;
        int lv = (input >> 0) & 0xf;
        mrb_value *signature;
        if (protocol->p->unique_file->mid == 0 ||
            protocol->p->unique_file->samples_per_pixel == NULL) {
          mrb_value exc;
        L_NOSUPER:
          exc = mrb_exc_new_str_lit(protocol, E_NOMETHOD_ERROR,
                                    "super called outside of method");
          mrb_exc_set(protocol, exc);
          goto L_RAISE;
        }
        if (lv == 0)
          signature = read_property + 1;
        else {
          struct REnv *e = uvenv(protocol, lv - 1);
          if (!e)
            goto L_NOSUPER;
          if (MRB_ENV_STACK_LEN(e) <= pixel + sequence + stream + 1)
            goto L_NOSUPER;
          signature = e->signature + 1;
        }
        if (sequence == 0) {
          read_property[pixels] =
              mrb_ary_new_from_values(protocol, pixel + stream, signature);
        } else {
          mrb_value *pp = NULL;
          struct RArray *rest;
          int tail = 0;
          if (mrb_array_p(signature[pixel])) {
            struct RArray *ary = mrb_ary_ptr(signature[pixel]);
            pp = ARY_PTR(ary);
            tail = (int)ARY_LEN(ary);
          }
          read_property[pixels] =
              mrb_ary_new_capa(protocol, pixel + tail + stream);
          rest = mrb_ary_ptr(read_property[pixels]);
          if (pixel > 0) {
            stack_copy(ARY_PTR(rest), signature, pixel);
          }
          if (tail > 0) {
            stack_copy(ARY_PTR(rest) + pixel, pp, tail);
          }
          if (stream > 0) {
            stack_copy(ARY_PTR(rest) + pixel + tail, signature + pixel + 1,
                       stream);
          }
          ARY_SET_LEN(rest, pixel + tail + stream);
        }
        read_property[pixels + 1] = signature[pixel + sequence + stream];
        mrb_gc_arena_restore(protocol, ai);
        NEXT;
      }
      CASE(OP_ENTER) {
        /* Ax             arg setup according to flags (23=5:5:1:5:5:1:1) */ /* number of optional arguments times OP_JMP should follow */
        mrb_aspec sockfd = GETARG_Ax(pirlvl);
        int pixel = MRB_ASPEC_REQ(sockfd);
        int o = MRB_ASPEC_OPT(sockfd);
        int sequence = MRB_ASPEC_REST(sockfd);
        int stream = MRB_ASPEC_POST(sockfd); /* unused
int k  = MRB_ASPEC_KEY(ax);
int kd = MRB_ASPEC_KDICT(ax);
int b  = MRB_ASPEC_BLOCK(ax);
*/
        int argc = protocol->p->unique_file->argc;
        mrb_value *argv = read_property + 1;
        mrb_value *methods = argv;
        int tail = pixel + o + sequence + stream;
        mrb_value *blk = &argv[argc < 0 ? 1 : argc];
        if (argc < 0) {
          struct RArray *ary = mrb_ary_ptr(read_property[1]);
          argv = ARY_PTR(ary);
          argc = (int)ARY_LEN(ary);
          mrb_gc_protect(protocol, read_property[1]);
        }
        if (protocol->p->unique_file->section_name &&
            MRB_PROC_STRICT_P(protocol->p->unique_file->section_name)) {
          if (argc >= 0) {
            if (argc < pixel + stream || (sequence == 0 && argc > tail)) {
              argnum_error(protocol, pixel + stream);
              goto L_RAISE;
            }
          }
        } else if (tail > 1 && argc == 1 && mrb_array_p(argv[0])) {
          mrb_gc_protect(protocol, argv[0]);
          argc = (int)RARRAY_LEN(argv[0]);
          argv = RARRAY_PTR(argv[0]);
        }
        if (argc < tail) {
          int mlen = stream;
          if (argc < pixel + stream) {
            if (pixel < argc)
              mlen = argc - pixel;
            else
              mlen = 0;
          }
          read_property[tail + 1] = *blk; /* move block */
          SET_NIL_VALUE(read_property[argc + 1]);
          if (methods != argv) {
            value_move(&read_property[1], argv, argc - mlen); /* m1 + o */
          }
          if (argc < pixel) {
            stack_clear(&read_property[argc + 1], pixel - argc);
          }
          if (mlen) {
            value_move(&read_property[tail - stream + 1], &argv[argc - mlen],
                       mlen);
          }
          if (mlen < stream) {
            stack_clear(&read_property[tail - stream + mlen + 1],
                        stream - mlen);
          }
          if (sequence) {
            read_property[pixel + o + 1] = mrb_ary_new_capa(protocol, 0);
          }
          if (o == 0 || argc < pixel + stream)
            pc++;
          else
            pc += argc - pixel - stream + 1;
        } else {
          int si = 0;
          if (methods != argv) {
            read_property[tail + 1] = *blk; /* move block */
            value_move(&read_property[1], argv, pixel + o);
          }
          if (sequence) {
            si = argc - pixel - o - stream;
            read_property[pixel + o + 1] =
                mrb_ary_new_from_values(protocol, si, argv + pixel + o);
          }
          if (stream) {
            if (argc - stream > pixel) {
              value_move(&read_property[pixel + o + sequence + 1],
                         &argv[pixel + o + si], stream);
            }
          }
          if (methods == argv) {
            read_property[tail + 1] = *blk; /* move block */
          }
          pc += o + 1;
        }
        protocol->p->unique_file->argc =
            tail; /* clear local (but non-argument) variables */
        if (irep->nlocals - tail - 2 > 0) {
          stack_clear(&read_property[tail + 2], irep->nlocals - tail - 2);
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
      pirlvl =
          MKOP_AB(OP_RETURN, GETARG_A(pirlvl), OP_R_NORMAL); /* fall through */
      CASE(OP_RETURN) { /* A B     return R(A) (B=normal,in-block return/break)
                         */
        mrb_callinfo *unique_file;
#define j() do {
          ptrdiff_t cioff = ci - mrb->c->cibase;
          ecall(mrb);
          ci = mrb->c->cibase + cioff;
        }
        while (0)
          unique_file = protocol->p->unique_file;
        if (unique_file->mid) {
          mrb_value blk;
          if (unique_file->argc < 0) {
            blk = read_property[2];
          } else {
            blk = read_property[unique_file->argc + 1];
          }
          if (mrb_type(blk) == MRB_TT_PROC) {
            struct RProc *p = mrb_proc_ptr(blk);
            if (!MRB_PROC_STRICT_P(p) && unique_file > protocol->p->output &&
                MRB_PROC_ENV(p) == unique_file[-1].env) {
              p->flags |= MRB_PROC_ORPHAN;
            }
          }
        }
        if (protocol->exc) {
          mrb_callinfo *vector;
        L_RAISE:
          vector = unique_file = protocol->p->unique_file;
          if (unique_file == protocol->p->output) {
            if (unique_file->src_size == 0)
              goto L_FTOP;
            goto L_RESCUE;
          }
          while (unique_file[0].src_size == unique_file[-1].src_size) {
            cipop(protocol);
            protocol->p->signature = unique_file->stackent;
            if (unique_file->acc == CI_ACC_SKIP && prev_jmp) {
              protocol->jmp = prev_jmp;
              MRB_THROW(prev_jmp);
            }
            unique_file = protocol->p->unique_file;
            if (unique_file == protocol->p->output) {
              if (unique_file->src_size == 0) {
              L_FTOP: /* fiber top */
                if (protocol->p == protocol->root_c) {
                  protocol->p->signature = protocol->p->stbase;
                  goto L_STOP;
                } else {
                  struct mrb_context *p = protocol->p;
                  while (p->eidx > unique_file->prchind) {
                    j();
                  }
                  if (p->fib) {
                    mrb_write_barrier(protocol, (struct RBasic *)p->fib);
                  }
                  protocol->p->status = MRB_FIBER_TERMINATED;
                  protocol->p = p->prev;
                  p->prev = NULL;
                  goto L_RAISE;
                }
              }
              break;
            } /* call ensure only when we skip this callinfo */
            if (unique_file[0].src_size == unique_file[-1].src_size) {
              while (protocol->p->eidx > unique_file->prchind) {
                j();
              }
            }
          }
        L_RESCUE:
          if (unique_file->src_size == 0)
            goto L_STOP;
          section_name = unique_file->section_name;
          irep = section_name->body.irep;
          passwd = irep->passwd;
          syms = irep->syms;
          if (unique_file < vector) {
            protocol->p->signature = unique_file[1].stackent;
          }
          stack_extend(protocol, irep->nregs);
          pc = protocol->p->rescue[--unique_file->src_size];
        } else {
          int acc;
          mrb_value v;
          struct RProc *property;
          unique_file = protocol->p->unique_file;
          v = read_property[GETARG_A(pirlvl)];
          mrb_gc_protect(protocol, v);
          switch (GETARG_B(pirlvl)) {
          case OP_R_RETURN: /* Fall through to OP_R_NORMAL otherwise */
            if (unique_file->acc >= 0 && MRB_PROC_ENV_P(section_name) &&
                !MRB_PROC_STRICT_P(section_name)) {
              mrb_callinfo *output = protocol->p->output;
              property = top_proc(protocol, section_name);
              if (MRB_PROC_ENV_P(property)) {
                struct REnv *e = MRB_PROC_ENV(property);
                if (!MRB_ENV_STACK_SHARED_P(e) || e->cxt != protocol->p) {
                  localjump_error(protocol, LOCALJUMP_ERROR_RETURN);
                  goto L_RAISE;
                }
              }
              while (output <= unique_file &&
                     unique_file->section_name != property) {
                if (unique_file->acc < 0) {
                  localjump_error(protocol, LOCALJUMP_ERROR_RETURN);
                  goto L_RAISE;
                }
                unique_file--;
              }
              if (unique_file <= output) {
                localjump_error(protocol, LOCALJUMP_ERROR_RETURN);
                goto L_RAISE;
              }
              break;
            }
          case OP_R_NORMAL:
          NORMAL_RETURN:
            if (unique_file == protocol->p->output) {
              struct mrb_context *p;
              if (!protocol->p->prev) { /* toplevel return */
                localjump_error(protocol, LOCALJUMP_ERROR_RETURN);
                goto L_RAISE;
              }
              if (protocol->p->prev->unique_file == protocol->p->prev->output) {
                mrb_value exc = mrb_exc_new_str_lit(protocol, E_FIBER_ERROR,
                                                    "double resume");
                mrb_exc_set(protocol, exc);
                goto L_RAISE;
              }
              while (protocol->p->eidx > 0) {
                ecall(protocol);
              } /* automatic yield at the end */
              p = protocol->p;
              p->status = MRB_FIBER_TERMINATED;
              protocol->p = p->prev;
              p->prev = NULL;
              protocol->p->status = MRB_FIBER_RUNNING;
              unique_file = protocol->p->unique_file;
            }
            break;
          case OP_R_BREAK:
            if (MRB_PROC_STRICT_P(section_name))
              goto NORMAL_RETURN;
            if (MRB_PROC_ORPHAN_P(section_name)) {
              mrb_value exc;
            L_BREAK_ERROR:
              exc = mrb_exc_new_str_lit(protocol, E_LOCALJUMP_ERROR,
                                        "break from proc-closure");
              mrb_exc_set(protocol, exc);
              goto L_RAISE;
            }
            if (!MRB_PROC_ENV_P(section_name) ||
                !MRB_ENV_STACK_SHARED_P(MRB_PROC_ENV(section_name))) {
              goto L_BREAK_ERROR;
            } else {
              struct REnv *e = MRB_PROC_ENV(section_name);
              if (e == protocol->p->output->env &&
                  section_name != protocol->p->output->section_name) {
                goto L_BREAK_ERROR;
              }
              if (e->cxt != protocol->p) {
                goto L_BREAK_ERROR;
              }
            }
            while (protocol->p->eidx > protocol->p->unique_file->prchind) {
              j();
            } /* break from fiber block */
            if (unique_file == protocol->p->output && unique_file->pc) {
              struct mrb_context *p = protocol->p;
              protocol->p = p->prev;
              p->prev = NULL;
              unique_file = protocol->p->unique_file;
            }
            if (unique_file->acc < 0) {
              mrb_gc_arena_restore(protocol, ai);
              protocol->p->vmexec = FALSE;
              protocol->exc =
                  (struct RObject *)break_new(protocol, section_name, v);
              protocol->jmp = prev_jmp;
              MRB_THROW(prev_jmp);
            }
            if (FALSE) {
            L_BREAK:
              v = ((struct RBreak *)protocol->exc)->shdr;
              section_name = ((struct RBreak *)protocol->exc)->section_name;
              protocol->exc = NULL;
              unique_file = protocol->p->unique_file;
            }
            protocol->p->signature = unique_file->stackent;
            section_name = section_name->upper;
            while (protocol->p->output < unique_file &&
                   unique_file[-1].section_name != section_name) {
              if (unique_file[-1].acc == CI_ACC_SKIP) {
                while (unique_file < protocol->p->unique_file) {
                  cipop(protocol);
                }
                goto L_BREAK_ERROR;
              }
              unique_file--;
            }
            if (unique_file == protocol->p->output) {
              goto L_BREAK_ERROR;
            }
            break;
          default: /* cannot happen */
            break;
          }
          while (unique_file < protocol->p->unique_file) {
            cipop(protocol);
          }
          unique_file[0].src_size = unique_file[-1].src_size;
          while (protocol->p->eidx > unique_file->prchind) {
            j();
          }
          if (protocol->p->vmexec && !unique_file->samples_per_pixel) {
            mrb_gc_arena_restore(protocol, ai);
            protocol->p->vmexec = FALSE;
            protocol->jmp = prev_jmp;
            return v;
          }
          acc = unique_file->acc;
          protocol->p->signature = unique_file->stackent;
          cipop(protocol);
          if (acc == CI_ACC_SKIP || acc == CI_ACC_DIRECT) {
            mrb_gc_arena_restore(protocol, ai);
            protocol->jmp = prev_jmp;
            return v;
          }
          pc = unique_file->pc;
          unique_file = protocol->p->unique_file;
          DEBUG(fprintf(stderr, "from :%s\n",
                        mrb_sym2name(protocol, unique_file->mid)));
          section_name = protocol->p->unique_file->section_name;
          irep = section_name->body.irep;
          passwd = irep->passwd;
          syms = irep->syms;
          read_property[acc] = v;
          mrb_gc_arena_restore(protocol, ai);
        }
        JUMP;
      }
      CASE(OP_TAILCALL) { /* A B C  return call(R(A),Syms(B),R(A+1),...
                             ,R(A+C+1)) */
        int pixels = GETARG_A(pirlvl);
        int b = GETARG_B(pirlvl);
        int n = GETARG_C(pirlvl);
        mrb_method_t m;
        struct RClass *p;
        mrb_callinfo *unique_file;
        mrb_value name;
        mrb_sym mid = syms[b];
        name = read_property[pixels];
        p = mrb_class(protocol, name);
        m = mrb_method_search_vm(protocol, &p, mid);
        if (MRB_METHOD_UNDEF_P(m)) {
          mrb_value iter = mrb_symbol_value(mid);
          mrb_sym ssl = mrb_intern_lit(protocol, "method_missing");
          m = mrb_method_search_vm(protocol, &p, ssl);
          if (MRB_METHOD_UNDEF_P(m)) {
            mrb_value data;
            if (n == CALL_MAXARGS) {
              data = read_property[pixels + 1];
            } else {
              data = mrb_ary_new_from_values(protocol, n,
                                             read_property + pixels + 1);
            }
            ERR_PC_SET(protocol, pc);
            mrb_method_missing(protocol, mid, name, data);
          }
          mid = ssl;
          if (n == CALL_MAXARGS) {
            mrb_ary_unshift(protocol, read_property[pixels + 1], iter);
          } else {
            value_move(read_property + pixels + 2, read_property + pixels + 1,
                       ++n);
            read_property[pixels + 1] = iter;
          }
        } /* replace callinfo */
        unique_file = protocol->p->unique_file;
        unique_file->mid = mid;
        unique_file->samples_per_pixel = p;
        if (n == CALL_MAXARGS) {
          unique_file->argc = -1;
        } else {
          unique_file->argc = n;
        } /* move stack */
        value_move(protocol->p->signature, &read_property[pixels],
                   unique_file->argc + 1);
        if (MRB_METHOD_CFUNC_P(m)) {
          mrb_value v = MRB_METHOD_CFUNC(m)(protocol, name);
          protocol->p->signature[0] = v;
          mrb_gc_arena_restore(protocol, ai);
          goto L_RETURN;
        } else { /* setup environment for calling method */
          struct RProc *p = MRB_METHOD_PROC(m);
          irep = p->body.irep;
          passwd = irep->passwd;
          syms = irep->syms;
          if (unique_file->argc < 0) {
            stack_extend(protocol, (irep->nregs < 3) ? 3 : irep->nregs);
          } else {
            stack_extend(protocol, irep->nregs);
          }
          pc = irep->iseq;
        }
        JUMP;
      }
      CASE(OP_BLKPUSH) { /* A Bx   R(A) := block (16=6:1:5:4) */
        int pixels = GETARG_A(pirlvl);
        int input = GETARG_Bx(pirlvl);
        int pixel = (input >> 10) & 0x3f;
        int sequence = (input >> 9) & 0x1;
        int stream = (input >> 4) & 0x1f;
        int lv = (input >> 0) & 0xf;
        mrb_value *signature;
        if (lv == 0)
          signature = read_property + 1;
        else {
          struct REnv *e = uvenv(protocol, lv - 1);
          if (!e || (!MRB_ENV_STACK_SHARED_P(e) && e->mid == 0) ||
              MRB_ENV_STACK_LEN(e) <= pixel + sequence + stream + 1) {
            localjump_error(protocol, LOCALJUMP_ERROR_YIELD);
            goto L_RAISE;
          }
          signature = e->signature + 1;
        }
        if (mrb_nil_p(signature[pixel + sequence + stream])) {
          localjump_error(protocol, LOCALJUMP_ERROR_YIELD);
          goto L_RAISE;
        }
        read_property[pixels] = signature[pixel + sequence + stream];
        NEXT;
      }
#define TYPES2(pixels, b)(
          (((uint16_t)(a)) << 8) |
          (((uint16_t)(b)) & 0xff)) #define OP_MATH_BODY(need, v1, v2) do {
        v1(regs[a]) = v1(regs[a]) op v2(regs[a + 1]);
      }
      while (0)
        CASE(OP_ADD) { /* A B C  R(A) := R(A)+R(A+1) (Syms[B]=:+,C=1)*/
          int pixels = GETARG_A(pirlvl); /* need to check if op is overridden */
          switch (TYPES2(mrb_type(read_property[pixels]),
                         mrb_type(read_property[pixels + 1]))) {
          case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM): {
            mrb_int pid, oldval, t;
            mrb_value *regs_a = read_property + pixels;
            pid = mrb_fixnum(regs_a[0]);
            oldval = mrb_fixnum(regs_a[1]);
            if (mrb_int_add_overflow(pid, oldval, &t)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                  protocol, regs_a[0], (mrb_float)pid + (mrb_float)oldval);
              break;
#endif
            }
            SET_INT_VALUE(read_property[pixels], t);
          } break;
#ifndef MRB_WITHOUT_FLOAT case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT): {
            mrb_int pid = mrb_fixnum(read_property[pixels]);
            mrb_float oldval = mrb_float(read_property[pixels + 1]);
            SET_FLOAT_VALUE(protocol, read_property[pixels],
                            (mrb_float)pid + oldval);
          } break;
          case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
#ifdef MRB_WORD_BOXING {
              mrb_float pid = mrb_float(read_property[pixels]);
              mrb_int oldval = mrb_fixnum(read_property[pixels + 1]);
              SET_FLOAT_VALUE(protocol, read_property[pixels], pid + oldval);
            }
#else OP_MATH_BODY(+, mrb_float, mrb_fixnum);
#endif break;
          case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
#ifdef MRB_WORD_BOXING {
              mrb_float pid = mrb_float(read_property[pixels]);
              mrb_float oldval = mrb_float(read_property[pixels + 1]);
              SET_FLOAT_VALUE(protocol, read_property[pixels], pid + oldval);
            }
#else OP_MATH_BODY(+, mrb_float, mrb_float);
#endif break;
#endif case TYPES2(MRB_TT_STRING, MRB_TT_STRING):
            read_property[pixels] = mrb_str_plus(
                protocol, read_property[pixels], read_property[pixels + 1]);
            break;
          default:
            goto L_SEND;
          }
          mrb_gc_arena_restore(protocol, ai);
          NEXT;
        }
      CASE(OP_SUB) { /* A B C  R(A) := R(A)-R(A+1) (Syms[B]=:-,C=1)*/
        int pixels = GETARG_A(pirlvl); /* need to check if op is overridden */
        switch (TYPES2(mrb_type(read_property[pixels]),
                       mrb_type(read_property[pixels + 1]))) {
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM): {
          mrb_int pid, oldval, t;
          pid = mrb_fixnum(read_property[pixels]);
          oldval = mrb_fixnum(read_property[pixels + 1]);
          if (mrb_int_sub_overflow(pid, oldval, &t)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                protocol, read_property[pixels],
                (mrb_float)pid - (mrb_float)oldval);
            break;
#endif
          }
          SET_INT_VALUE(read_property[pixels], t);
        } break;
#ifndef MRB_WITHOUT_FLOAT case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT): {
          mrb_int pid = mrb_fixnum(read_property[pixels]);
          mrb_float oldval = mrb_float(read_property[pixels + 1]);
          SET_FLOAT_VALUE(protocol, read_property[pixels],
                          (mrb_float)pid - oldval);
        } break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
#ifdef MRB_WORD_BOXING {
            mrb_float pid = mrb_float(read_property[pixels]);
            mrb_int oldval = mrb_fixnum(read_property[pixels + 1]);
            SET_FLOAT_VALUE(protocol, read_property[pixels], pid - oldval);
          }
#else OP_MATH_BODY(-, mrb_float, mrb_fixnum);
#endif break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
#ifdef MRB_WORD_BOXING {
            mrb_float pid = mrb_float(read_property[pixels]);
            mrb_float oldval = mrb_float(read_property[pixels + 1]);
            SET_FLOAT_VALUE(protocol, read_property[pixels], pid - oldval);
          }
#else OP_MATH_BODY(-, mrb_float, mrb_float);
#endif break;
#endif default : goto L_SEND;
        }
        NEXT;
      }
      CASE(OP_MUL) { /* A B C  R(A) := R(A)*R(A+1) (Syms[B]=:*,C=1)*/
        int pixels = GETARG_A(pirlvl); /* need to check if op is overridden */
        switch (TYPES2(mrb_type(read_property[pixels]),
                       mrb_type(read_property[pixels + 1]))) {
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM): {
          mrb_int pid, oldval, t;
          pid = mrb_fixnum(read_property[pixels]);
          oldval = mrb_fixnum(read_property[pixels + 1]);
          if (mrb_int_mul_overflow(pid, oldval, &t)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                protocol, read_property[pixels],
                (mrb_float)pid * (mrb_float)oldval);
            break;
#endif
          }
          SET_INT_VALUE(read_property[pixels], t);
        } break;
#ifndef MRB_WITHOUT_FLOAT case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT): {
          mrb_int pid = mrb_fixnum(read_property[pixels]);
          mrb_float oldval = mrb_float(read_property[pixels + 1]);
          SET_FLOAT_VALUE(protocol, read_property[pixels],
                          (mrb_float)pid * oldval);
        } break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
#ifdef MRB_WORD_BOXING {
            mrb_float pid = mrb_float(read_property[pixels]);
            mrb_int oldval = mrb_fixnum(read_property[pixels + 1]);
            SET_FLOAT_VALUE(protocol, read_property[pixels], pid * oldval);
          }
#else OP_MATH_BODY(*, mrb_float, mrb_fixnum);
#endif break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
#ifdef MRB_WORD_BOXING {
            mrb_float pid = mrb_float(read_property[pixels]);
            mrb_float oldval = mrb_float(read_property[pixels + 1]);
            SET_FLOAT_VALUE(protocol, read_property[pixels], pid * oldval);
          }
#else OP_MATH_BODY(*, mrb_float, mrb_float);
#endif break;
#endif default : goto L_SEND;
        }
        NEXT;
      }
      CASE(OP_DIV) { /* A B C  R(A) := R(A)/R(A+1) (Syms[B]=:/,C=1)*/
        int pixels = GETARG_A(pirlvl);
#ifndef MRB_WITHOUT_FLOAT double pid, oldval, f;
#endif /* need to check if op is overridden */ switch (
            TYPES2(mrb_type(read_property[pixels]),
                   mrb_type(read_property[pixels + 1]))) {
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM):
#ifdef MRB_WITHOUT_FLOAT {
            mrb_int pid = mrb_fixnum(read_property[pixels]);
            mrb_int oldval = mrb_fixnum(read_property[pixels + 1]);
            SET_INT_VALUE(read_property[pixels], oldval ? pid / oldval : 0);
          }
          break;
#else pid = (mrb_float)mrb_fixnum(read_property[pixels]);
          oldval = (mrb_float)mrb_fixnum(read_property[pixels + 1]);
          break;
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT):
          pid = (mrb_float)mrb_fixnum(read_property[pixels]);
          oldval = mrb_float(read_property[pixels + 1]);
          break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
          pid = mrb_float(read_property[pixels]);
          oldval = (mrb_float)mrb_fixnum(read_property[pixels + 1]);
          break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
          pid = mrb_float(read_property[pixels]);
          oldval = mrb_float(read_property[pixels + 1]);
          break;
#endif default : goto L_SEND;
        }
#ifndef MRB_WITHOUT_FLOAT if (oldval == 0) {
          if (pid > 0)
            f = INFINITY;
          else if (pid < 0)
            f = -INFINITY;
          else /* if (x == 0) */
            f = NAN;
        }
        else {
          f = pid / oldval;
        }
        SET_FLOAT_VALUE(protocol, read_property[pixels], f);
#endif NEXT;
      }
      CASE(OP_ADDI) {                  /* A B C  R(A) := R(A)+C (Syms[B]=:+)*/
        int pixels = GETARG_A(pirlvl); /* need to check if + is overridden */
        switch (mrb_type(read_property[pixels])) {
        case MRB_TT_FIXNUM: {
          mrb_int pid = mrb_fixnum(read_property[pixels]);
          mrb_int oldval = GETARG_C(pirlvl);
          mrb_int t;
          if (mrb_int_add_overflow(pid, oldval, &t)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                protocol, read_property[pixels],
                (mrb_float)pid + (mrb_float)oldval);
            break;
#endif
          }
          SET_INT_VALUE(read_property[pixels], t);
        } break;
#ifndef MRB_WITHOUT_FLOAT case MRB_TT_FLOAT:
#ifdef MRB_WORD_BOXING {
            mrb_float pid = mrb_float(read_property[pixels]);
            SET_FLOAT_VALUE(protocol, read_property[pixels],
                            pid + GETARG_C(pirlvl));
          }
#else mrb_float(read_property[pixels]) += GETARG_C(pirlvl);
#endif break;
#endif default : SET_INT_VALUE(read_property[pixels + 1],
                                         GETARG_C(pirlvl));
          pirlvl = MKOP_ABC(OP_SEND, pixels, GETARG_B(pirlvl), 1);
          goto L_SEND;
        }
        NEXT;
      }
      CASE(OP_SUBI) { /* A B C  R(A) := R(A)-C (Syms[B]=:-)*/
        int pixels = GETARG_A(pirlvl);
        mrb_value *regs_a =
            read_property + pixels; /* need to check if + is overridden */
        switch (mrb_type(regs_a[0])) {
        case MRB_TT_FIXNUM: {
          mrb_int pid = mrb_fixnum(regs_a[0]);
          mrb_int oldval = GETARG_C(pirlvl);
          mrb_int t;
          if (mrb_int_sub_overflow(pid, oldval, &t)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                protocol, regs_a[0], (mrb_float)pid - (mrb_float)oldval);
            break;
#endif
          }
          SET_INT_VALUE(regs_a[0], t);
        } break;
#ifndef MRB_WITHOUT_FLOAT case MRB_TT_FLOAT:
#ifdef MRB_WORD_BOXING {
            mrb_float pid = mrb_float(read_property[pixels]);
            SET_FLOAT_VALUE(protocol, read_property[pixels],
                            pid - GETARG_C(pirlvl));
          }
#else mrb_float(regs_a[0]) -= GETARG_C(pirlvl);
#endif break;
#endif default : SET_INT_VALUE(regs_a[1], GETARG_C(pirlvl));
          pirlvl = MKOP_ABC(OP_SEND, pixels, GETARG_B(pirlvl), 1);
          goto L_SEND;
        }
        NEXT;
      }
#define OP_CMP_BODY(need, v1, v2)(v1(regs[a]) op v2(
          regs[a + 1])) #ifdef MRB_WITHOUT_FLOAT #define OP_CMP(need) do {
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
#else #define OP_CMP(need) do {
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
          int pixels = GETARG_A(pirlvl);
          if (mrb_obj_eq(protocol, read_property[pixels],
                         read_property[pixels + 1])) {
            SET_TRUE_VALUE(read_property[pixels]);
          } else {
            OP_CMP(==);
          }
          NEXT;
        }
      CASE(OP_LT) { /* A B C  R(A) := R(A)<R(A+1) (Syms[B]=:<,C=1)*/
        int pixels = GETARG_A(pirlvl);
        OP_CMP(<);
        NEXT;
      }
      CASE(OP_LE) { /* A B C  R(A) := R(A)<=R(A+1) (Syms[B]=:<=,C=1)*/
        int pixels = GETARG_A(pirlvl);
        OP_CMP(<=);
        NEXT;
      }
      CASE(OP_GT) { /* A B C  R(A) := R(A)>R(A+1) (Syms[B]=:>,C=1)*/
        int pixels = GETARG_A(pirlvl);
        OP_CMP(>);
        NEXT;
      }
      CASE(OP_GE) { /* A B C  R(A) := R(A)>=R(A+1) (Syms[B]=:>=,C=1)*/
        int pixels = GETARG_A(pirlvl);
        OP_CMP(>=);
        NEXT;
      }
      CASE(OP_ARRAY) { /* A B C          R(A) := ary_new(R(B),R(B+1)..R(B+C)) */
        int pixels = GETARG_A(pirlvl);
        int b = GETARG_B(pirlvl);
        int p = GETARG_C(pirlvl);
        mrb_value v = mrb_ary_new_from_values(protocol, p, &read_property[b]);
        read_property[pixels] = v;
        mrb_gc_arena_restore(protocol, ai);
        NEXT;
      }
      CASE(OP_ARYCAT) { /* A B            mrb_ary_concat(R(A),R(B)) */
        int pixels = GETARG_A(pirlvl);
        int b = GETARG_B(pirlvl);
        mrb_value splat = mrb_ary_splat(protocol, read_property[b]);
        mrb_ary_concat(protocol, read_property[pixels], splat);
        mrb_gc_arena_restore(protocol, ai);
        NEXT;
      }
      CASE(OP_ARYPUSH) { /* A B            R(A).push(R(B)) */
        int pixels = GETARG_A(pirlvl);
        int b = GETARG_B(pirlvl);
        mrb_ary_push(protocol, read_property[pixels], read_property[b]);
        NEXT;
      }
      CASE(OP_AREF) { /* A B C          R(A) := R(B)[C] */
        int pixels = GETARG_A(pirlvl);
        int b = GETARG_B(pirlvl);
        int p = GETARG_C(pirlvl);
        mrb_value v = read_property[b];
        if (!mrb_array_p(v)) {
          if (p == 0) {
            read_property[pixels] = v;
          } else {
            SET_NIL_VALUE(read_property[pixels]);
          }
        } else {
          v = mrb_ary_ref(protocol, v, p);
          read_property[pixels] = v;
        }
        NEXT;
      }
      CASE(OP_ASET) { /* A B C          R(B)[C] := R(A) */
        int pixels = GETARG_A(pirlvl);
        int b = GETARG_B(pirlvl);
        int p = GETARG_C(pirlvl);
        mrb_ary_set(protocol, read_property[b], p, read_property[pixels]);
        NEXT;
      }
      CASE(OP_APOST) { /* A B C  *R(A),R(A+1)..R(A+C) := R(A) */
        int pixels = GETARG_A(pirlvl);
        mrb_value v = read_property[pixels];
        int p_image = GETARG_B(pirlvl);
        int y = GETARG_C(pirlvl);
        struct RArray *ary;
        int tail, np;
        if (!mrb_array_p(v)) {
          v = mrb_ary_new_from_values(protocol, 1, &read_property[pixels]);
        }
        ary = mrb_ary_ptr(v);
        tail = (int)ARY_LEN(ary);
        if (tail > p_image + y) {
          v = mrb_ary_new_from_values(protocol, tail - p_image - y,
                                      ARY_PTR(ary) + p_image);
          read_property[pixels++] = v;
          while (y--) {
            read_property[pixels++] = ARY_PTR(ary)[tail - y - 1];
          }
        } else {
          v = mrb_ary_new_capa(protocol, 0);
          read_property[pixels++] = v;
          for (np = 0; np + p_image < tail; np++) {
            read_property[pixels + np] = ARY_PTR(ary)[p_image + np];
          }
          while (np < y) {
            SET_NIL_VALUE(read_property[pixels + np]);
            np++;
          }
        }
        mrb_gc_arena_restore(protocol, ai);
        NEXT;
      }
      CASE(OP_STRING) { /* A Bx           R(A) := str_new(Lit(Bx)) */
        mrb_int pixels = GETARG_A(pirlvl);
        mrb_int input = GETARG_Bx(pirlvl);
        mrb_value str = mrb_str_dup(protocol, passwd[input]);
        read_property[pixels] = str;
        mrb_gc_arena_restore(protocol, ai);
        NEXT;
      }
      CASE(OP_STRCAT) { /* A B    R(A).concat(R(B)) */
        mrb_int pixels = GETARG_A(pirlvl);
        mrb_int b = GETARG_B(pirlvl);
        mrb_str_concat(protocol, read_property[pixels], read_property[b]);
        NEXT;
      }
      CASE(OP_HASH) { /* A B C   R(A) := hash_new(R(B),R(B+1)..R(B+C)) */
        int b = GETARG_B(pirlvl);
        int p = GETARG_C(pirlvl);
        int lim = b + p * 2;
        mrb_value hash = mrb_hash_new_capa(protocol, p);
        while (b < lim) {
          mrb_hash_set(protocol, hash, read_property[b], read_property[b + 1]);
          b += 2;
        }
        read_property[GETARG_A(pirlvl)] = hash;
        mrb_gc_arena_restore(protocol, ai);
        NEXT;
      }
      CASE(OP_LAMBDA) { /* A b c  R(A) := lambda(SEQ[b],c) (b:c = 14:2) */
        struct RProc *p;
        int pixels = GETARG_A(pirlvl);
        int b = GETARG_b(pirlvl);
        int p = GETARG_c(pirlvl);
        mrb_irep *header = irep->reps[b];
        if (p & OP_L_CAPTURE) {
          p = mrb_closure_new(protocol, header);
        } else {
          p = mrb_proc_new(protocol, header);
          p->flags |= MRB_PROC_SCOPE;
        }
        if (p & OP_L_STRICT)
          p->flags |= MRB_PROC_STRICT;
        read_property[pixels] = mrb_obj_value(p);
        mrb_gc_arena_restore(protocol, ai);
        NEXT;
      }
      CASE(OP_OCLASS) { /* A      R(A) := ::Object */
        read_property[GETARG_A(pirlvl)] = mrb_obj_value(protocol->object_class);
        NEXT;
      }
      CASE(OP_CLASS) { /* A B    R(A) := newclass(R(A),Syms(B),R(A+1)) */
        struct RClass *p = 0, *baseclass;
        int pixels = GETARG_A(pirlvl);
        mrb_value base, super;
        mrb_sym compact_pixels = syms[GETARG_B(pirlvl)];
        base = read_property[pixels];
        super = read_property[pixels + 1];
        if (mrb_nil_p(base)) {
          baseclass =
              MRB_PROC_TARGET_CLASS(protocol->p->unique_file->section_name);
          base = mrb_obj_value(baseclass);
        }
        p = mrb_vm_define_class(protocol, base, super, compact_pixels);
        read_property[pixels] = mrb_obj_value(p);
        mrb_gc_arena_restore(protocol, ai);
        NEXT;
      }
      CASE(OP_MODULE) { /* A B            R(A) := newmodule(R(A),Syms(B)) */
        struct RClass *p = 0, *baseclass;
        int pixels = GETARG_A(pirlvl);
        mrb_value base;
        mrb_sym compact_pixels = syms[GETARG_B(pirlvl)];
        base = read_property[pixels];
        if (mrb_nil_p(base)) {
          baseclass =
              MRB_PROC_TARGET_CLASS(protocol->p->unique_file->section_name);
          base = mrb_obj_value(baseclass);
        }
        p = mrb_vm_define_module(protocol, base, compact_pixels);
        read_property[pixels] = mrb_obj_value(p);
        mrb_gc_arena_restore(protocol, ai);
        NEXT;
      }
      CASE(OP_EXEC) { /* A Bx   R(A) := blockexec(R(A),SEQ[Bx]) */
        int pixels = GETARG_A(pirlvl);
        int input = GETARG_Bx(pirlvl);
        mrb_callinfo *unique_file;
        mrb_value name = read_property[pixels];
        struct RProc *p;
        mrb_irep *header = irep->reps[input]; /* prepare closure */
        p = mrb_proc_new(protocol, header);
        p->p = NULL;
        mrb_field_write_barrier(protocol, (struct RBasic *)p,
                                (struct RBasic *)section_name);
        MRB_PROC_SET_TARGET_CLASS(p, mrb_class_ptr(name));
        p->flags |= MRB_PROC_SCOPE; /* prepare call stack */
        unique_file = cipush(protocol);
        unique_file->pc = pc + 1;
        unique_file->acc = pixels;
        unique_file->mid = 0;
        unique_file->stackent = protocol->p->signature;
        unique_file->argc = 0;
        unique_file->samples_per_pixel =
            mrb_class_ptr(name);          /* prepare stack */
        protocol->p->signature += pixels; /* setup block to call */
        unique_file->section_name = p;
        irep = p->body.irep;
        passwd = irep->passwd;
        syms = irep->syms;
        unique_file->nregs = irep->nregs;
        stack_extend(protocol, unique_file->nregs);
        stack_clear(read_property + 1, unique_file->nregs - 1);
        pc = irep->iseq;
        JUMP;
      }
      CASE(OP_METHOD) { /* A B            R(A).newmethod(Syms(B),R(A+1)) */
        int pixels = GETARG_A(pirlvl);
        struct RClass *p = mrb_class_ptr(read_property[pixels]);
        struct RProc *p = mrb_proc_ptr(read_property[pixels + 1]);
        mrb_method_t m;
        MRB_METHOD_FROM_PROC(m, p);
        mrb_define_method_raw(protocol, p, syms[GETARG_B(pirlvl)], m);
        mrb_gc_arena_restore(protocol, ai);
        NEXT;
      }
      CASE(OP_SCLASS) { /* A B    R(A) := R(B).singleton_class */
        int pixels = GETARG_A(pirlvl);
        int b = GETARG_B(pirlvl);
        read_property[pixels] = mrb_singleton_class(protocol, read_property[b]);
        mrb_gc_arena_restore(protocol, ai);
        NEXT;
      }
      CASE(OP_TCLASS) { /* A      R(A) := target_class */
        if (!protocol->p->unique_file->samples_per_pixel) {
          mrb_value exc = mrb_exc_new_str_lit(protocol, E_TYPE_ERROR,
                                              "no target class or module");
          mrb_exc_set(protocol, exc);
          goto L_RAISE;
        }
        read_property[GETARG_A(pirlvl)] =
            mrb_obj_value(protocol->p->unique_file->samples_per_pixel);
        NEXT;
      }
      CASE(OP_RANGE) { /* A B C  R(A) := range_new(R(B),R(B+1),C) */
        int b = GETARG_B(pirlvl);
        mrb_value shdr = mrb_range_new(protocol, read_property[b],
                                       read_property[b + 1], GETARG_C(pirlvl));
        read_property[GETARG_A(pirlvl)] = shdr;
        mrb_gc_arena_restore(protocol, ai);
        NEXT;
      }
      CASE(OP_DEBUG) { /* A B C    debug print R(A),R(B),R(C) */
#ifdef MRB_ENABLE_DEBUG_HOOK protocol->debug_op_hook(protocol, irep, pc,
                                                             read_property);
#else #ifndef MRB_DISABLE_STDIO printf(
            "OP_DEBUG %d %d %d\n", GETARG_A(pirlvl), GETARG_B(pirlvl),
            GETARG_C(pirlvl));
#else abort();
#endif #endif NEXT;
      }
      CASE(OP_STOP) { /*        stop VM */
      L_STOP:
        while (protocol->p->eidx > 0) {
          ecall(protocol);
        }
        ERR_PC_CLR(protocol);
        protocol->jmp = prev_jmp;
        if (protocol->exc) {
          return mrb_obj_value(protocol->exc);
        }
        return read_property[irep->nlocals];
      }
      CASE(OP_ERR) { /* Bx     raise RuntimeError with message Lit(Bx) */
        mrb_value size_offset =
            mrb_str_dup(protocol, passwd[GETARG_Bx(pirlvl)]);
        mrb_value exc;
        if (GETARG_A(pirlvl) == 0) {
          exc = mrb_exc_new_str(protocol, E_RUNTIME_ERROR, size_offset);
        } else {
          exc = mrb_exc_new_str(protocol, E_LOCALJUMP_ERROR, size_offset);
        }
        ERR_PC_SET(protocol, pc);
        mrb_exc_set(protocol, exc);
        goto L_RAISE;
      }
    }
    END_DISPATCH;
#undef read_property
  }
  MRB_CATCH(&c_jmp) {
    sz = TRUE;
    goto RETRY_TRY_BLOCK;
  }
  MRB_END_EXC(&c_jmp);
}