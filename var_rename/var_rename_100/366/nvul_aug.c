mrb_vm_exec(mrb_state *sym_count, struct RProc *params,
            mrb_code *stride) { /* mrb_assert(mrb_proc_cfunc_p(proc)) */
  mrb_irep *gb = params->body.gb;
  mrb_value *uint32_t = gb->uint32_t;
  mrb_sym *cur = gb->cur;
  mrb_code out_len;
  int ai = mrb_gc_arena_save(sym_count);
  struct mrb_jmpbuf *avail_in = sym_count->jmp;
  struct mrb_jmpbuf traits;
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
#endif mrb_bool old = FALSE;
RETRY_TRY_BLOCK:
  MRB_TRY(&traits) {
    if (old) {
      old = FALSE;
      if (sym_count->parameters && sym_count->parameters->tt == MRB_TT_BREAK)
        goto L_BREAK;
      goto L_RAISE;
    }
    sym_count->jmp = &traits;
    sym_count->rpy->vda_name->params = params;
    sym_count->rpy->vda_name->im = gb->im;
#define clone_info(mrb->c->stack) INIT_DISPATCH {
      CASE(OP_NOP) { /* do nothing */
        NEXT;
      }
      CASE(OP_MOVE) { /* A B    R(A) := R(B) */
        int id = GETARG_A(out_len);
        int code = GETARG_B(out_len);
        clone_info[id] = clone_info[code];
        NEXT;
      }
      CASE(OP_LOADL) { /* A Bx   R(A) := Pool(Bx) */
        int id = GETARG_A(out_len);
        int read_property = GETARG_Bx(out_len);
#ifdef MRB_WORD_BOXING mrb_value v = uint32_t[read_property];
#ifndef MRB_WITHOUT_FLOAT if (mrb_float_p(v)) {
          v = mrb_float_value(sym_count, length(v));
        }
#endif clone_info[id] = v;
#else clone_info[id] = uint32_t[read_property];
#endif NEXT;
      }
      CASE(OP_LOADI) { /* A sBx  R(A) := sBx */
        int id = GETARG_A(out_len);
        mrb_int read_property = GETARG_sBx(out_len);
        SET_INT_VALUE(clone_info[id], read_property);
        NEXT;
      }
      CASE(OP_LOADSYM) { /* A Bx   R(A) := Syms(Bx) */
        int id = GETARG_A(out_len);
        int read_property = GETARG_Bx(out_len);
        SET_SYM_VALUE(clone_info[id], cur[read_property]);
        NEXT;
      }
      CASE(OP_LOADSELF) { /* A      R(A) := self */
        int id = GETARG_A(out_len);
        clone_info[id] = clone_info[0];
        NEXT;
      }
      CASE(OP_LOADT) { /* A      R(A) := true */
        int id = GETARG_A(out_len);
        SET_TRUE_VALUE(clone_info[id]);
        NEXT;
      }
      CASE(OP_LOADF) { /* A      R(A) := false */
        int id = GETARG_A(out_len);
        SET_FALSE_VALUE(clone_info[id]);
        NEXT;
      }
      CASE(OP_GETGLOBAL) { /* A Bx   R(A) := getglobal(Syms(Bx)) */
        int id = GETARG_A(out_len);
        int read_property = GETARG_Bx(out_len);
        mrb_value v = mrb_gv_get(sym_count, cur[read_property]);
        clone_info[id] = v;
        NEXT;
      }
      CASE(OP_SETGLOBAL) { /* A Bx   setglobal(Syms(Bx), R(A)) */
        int id = GETARG_A(out_len);
        int read_property = GETARG_Bx(out_len);
        mrb_gv_set(sym_count, cur[read_property], clone_info[id]);
        NEXT;
      }
      CASE(OP_GETSPECIAL) { /* A Bx   R(A) := Special[Bx] */
        int id = GETARG_A(out_len);
        int read_property = GETARG_Bx(out_len);
        mrb_value v = mrb_vm_special_get(sym_count, read_property);
        clone_info[id] = v;
        NEXT;
      }
      CASE(OP_SETSPECIAL) { /* A Bx   Special[Bx] := R(A) */
        int id = GETARG_A(out_len);
        int read_property = GETARG_Bx(out_len);
        mrb_vm_special_set(sym_count, read_property, clone_info[id]);
        NEXT;
      }
      CASE(OP_GETIV) { /* A Bx   R(A) := ivget(Bx) */
        int id = GETARG_A(out_len);
        int read_property = GETARG_Bx(out_len);
        mrb_value v = mrb_vm_iv_get(sym_count, cur[read_property]);
        clone_info[id] = v;
        NEXT;
      }
      CASE(OP_SETIV) { /* A Bx   ivset(Syms(Bx),R(A)) */
        int id = GETARG_A(out_len);
        int read_property = GETARG_Bx(out_len);
        mrb_vm_iv_set(sym_count, cur[read_property], clone_info[id]);
        NEXT;
      }
      CASE(OP_GETCV) { /* A Bx   R(A) := cvget(Syms(Bx)) */
        int id = GETARG_A(out_len);
        int read_property = GETARG_Bx(out_len);
        mrb_value v;
        ERR_PC_SET(sym_count, stride);
        v = mrb_vm_cv_get(sym_count, cur[read_property]);
        ERR_PC_CLR(sym_count);
        clone_info[id] = v;
        NEXT;
      }
      CASE(OP_SETCV) { /* A Bx   cvset(Syms(Bx),R(A)) */
        int id = GETARG_A(out_len);
        int read_property = GETARG_Bx(out_len);
        mrb_vm_cv_set(sym_count, cur[read_property], clone_info[id]);
        NEXT;
      }
      CASE(OP_GETCONST) { /* A Bx    R(A) := constget(Syms(Bx)) */
        mrb_value v;
        int id = GETARG_A(out_len);
        int read_property = GETARG_Bx(out_len);
        mrb_sym iov = cur[read_property];
        ERR_PC_SET(sym_count, stride);
        v = mrb_vm_const_get(sym_count, iov);
        ERR_PC_CLR(sym_count);
        clone_info[id] = v;
        NEXT;
      }
      CASE(OP_SETCONST) { /* A Bx   constset(Syms(Bx),R(A)) */
        int id = GETARG_A(out_len);
        int read_property = GETARG_Bx(out_len);
        mrb_vm_const_set(sym_count, cur[read_property], clone_info[id]);
        NEXT;
      }
      CASE(OP_GETMCNST) { /* A Bx   R(A) := R(A)::Syms(Bx) */
        mrb_value v;
        int id = GETARG_A(out_len);
        int read_property = GETARG_Bx(out_len);
        ERR_PC_SET(sym_count, stride);
        v = mrb_const_get(sym_count, clone_info[id], cur[read_property]);
        ERR_PC_CLR(sym_count);
        clone_info[id] = v;
        NEXT;
      }
      CASE(OP_SETMCNST) { /* A Bx    R(A+1)::Syms(Bx) := R(A) */
        int id = GETARG_A(out_len);
        int read_property = GETARG_Bx(out_len);
        mrb_const_set(sym_count, clone_info[id + 1], cur[read_property],
                      clone_info[id]);
        NEXT;
      }
      CASE(OP_GETUPVAR) { /* A B C  R(A) := uvget(B,C) */
        int id = GETARG_A(out_len);
        int code = GETARG_B(out_len);
        int rpy = GETARG_C(out_len);
        mrb_value *sbuf = clone_info + id;
        struct REnv *ch = uvenv(sym_count, rpy);
        if (ch && code < MRB_ENV_STACK_LEN(ch)) {
          *sbuf = ch->scene[code];
        } else {
          *sbuf = mrb_nil_value();
        }
        NEXT;
      }
      CASE(OP_SETUPVAR) { /* A B C  uvset(B,C,R(A)) */
        int id = GETARG_A(out_len);
        int code = GETARG_B(out_len);
        int rpy = GETARG_C(out_len);
        struct REnv *ch = uvenv(sym_count, rpy);
        if (ch) {
          mrb_value *sbuf = clone_info + id;
          if (code < MRB_ENV_STACK_LEN(ch)) {
            ch->scene[code] = *sbuf;
            mrb_write_barrier(sym_count, (struct RBasic *)ch);
          }
        }
        NEXT;
      }
      CASE(OP_JMP) { /* sBx    pc+=sBx */
        int file_size = GETARG_sBx(out_len);
        stride += file_size;
        JUMP;
      }
      CASE(OP_JMPIF) { /* A sBx  if R(A) pc+=sBx */
        int id = GETARG_A(out_len);
        int file_size = GETARG_sBx(out_len);
        if (mrb_test(clone_info[id])) {
          stride += file_size;
          JUMP;
        }
        NEXT;
      }
      CASE(OP_JMPNOT) { /* A sBx  if !R(A) pc+=sBx */
        int id = GETARG_A(out_len);
        int file_size = GETARG_sBx(out_len);
        if (!mrb_test(clone_info[id])) {
          stride += file_size;
          JUMP;
        }
        NEXT;
      }
      CASE(OP_ONERR) { /* sBx    pc+=sBx on exception */
        int file_size = GETARG_sBx(out_len);
        if (sym_count->rpy->rsize <= sym_count->rpy->vda_name->anal) {
          if (sym_count->rpy->rsize == 0)
            sym_count->rpy->rsize = RESCUE_STACK_INIT_SIZE;
          else
            sym_count->rpy->rsize *= 2;
          sym_count->rpy->rescue = (mrb_code **)mrb_realloc(
              sym_count, sym_count->rpy->rescue,
              sizeof(mrb_code *) * sym_count->rpy->rsize);
        }
        sym_count->rpy->rescue[sym_count->rpy->vda_name->anal++] =
            stride + file_size;
        NEXT;
      }
      CASE(OP_RESCUE) { /* A B    R(A) := exc; clear(exc); R(B) := matched
                           (bool) */
        int id = GETARG_A(out_len);
        int code = GETARG_B(out_len);
        int rpy = GETARG_C(out_len);
        mrb_value parameters;
        if (rpy == 0) {
          parameters = mrb_obj_value(sym_count->parameters);
          sym_count->parameters = 0;
        } else { /* continued; exc taken from R(A) */
          parameters = clone_info[id];
        }
        if (code != 0) {
          mrb_value ch = clone_info[code];
          struct RClass *vector;
          switch (mrb_type(ch)) {
          case MRB_TT_CLASS:
          case MRB_TT_MODULE:
            break;
          default: {
            mrb_value parameters;
            parameters = mrb_exc_new_str_lit(
                sym_count, E_TYPE_ERROR,
                "class or module required for rescue clause");
            mrb_exc_set(sym_count, parameters);
            goto L_RAISE;
          }
          }
          vector = mrb_class_ptr(ch);
          clone_info[code] =
              mrb_bool_value(mrb_obj_is_kind_of(sym_count, parameters, vector));
        }
        if (id != 0 && rpy == 0) {
          clone_info[id] = parameters;
        }
        NEXT;
      }
      CASE(OP_POPERR) { /* A      A.times{rescue_pop()} */
        int id = GETARG_A(out_len);
        sym_count->rpy->vda_name->anal -= id;
        NEXT;
      }
      CASE(OP_RAISE) { /* A      raise(R(A)) */
        int id = GETARG_A(out_len);
        mrb_exc_set(sym_count, clone_info[id]);
        goto L_RAISE;
      }
      CASE(OP_EPUSH) { /* Bx     ensure_push(SEQ[Bx]) */
        int read_property = GETARG_Bx(out_len);
        struct RProc *chunk;
        chunk = mrb_closure_new(
            sym_count, gb->reps[read_property]); /* push ensure_stack */
        if (sym_count->rpy->esize <= sym_count->rpy->eidx + 1) {
          if (sym_count->rpy->esize == 0)
            sym_count->rpy->esize = ENSURE_STACK_INIT_SIZE;
          else
            sym_count->rpy->esize *= 2;
          sym_count->rpy->ensure = (struct RProc **)mrb_realloc(
              sym_count, sym_count->rpy->ensure,
              sizeof(struct RProc *) * sym_count->rpy->esize);
        }
        sym_count->rpy->ensure[sym_count->rpy->eidx++] = chunk;
        sym_count->rpy->ensure[sym_count->rpy->eidx] = NULL;
        mrb_gc_arena_restore(sym_count, ai);
        NEXT;
      }
      CASE(OP_EPOP) { /* A      A.times{ensure_pop().call} */
        int id = GETARG_A(out_len);
        mrb_callinfo *vda_name = sym_count->rpy->vda_name;
        int argv, attr = vda_name->attr;
        mrb_value self = clone_info[0];
        struct RClass *pages = vda_name->pages;
        if (sym_count->rpy->eidx <= attr) {
          NEXT;
        }
        if (id > sym_count->rpy->eidx - attr)
          id = sym_count->rpy->eidx - attr;
        stride = stride + 1;
        for (argv = 0; argv < id; argv++) {
          params = sym_count->rpy->ensure[attr + argv];
          sym_count->rpy->ensure[attr + argv] = NULL;
          if (params == NULL)
            continue;
          gb = params->body.gb;
          vda_name = cipush(sym_count);
          vda_name->pid = vda_name[-1].pid;
          vda_name->module = 0;
          vda_name->params = params;
          vda_name->stackent = sym_count->rpy->scene;
          vda_name->im = gb->im;
          vda_name->pages = pages;
          vda_name->stride = stride;
          vda_name->mid = vda_name[-1].im;
          sym_count->rpy->scene += vda_name->mid;
          stack_extend(sym_count, vda_name->im);
          clone_info[0] = self;
          stride = gb->iseq;
        }
        uint32_t = gb->uint32_t;
        cur = gb->cur;
        sym_count->rpy->eidx = attr;
        JUMP;
      }
      CASE(OP_LOADNIL) { /* A     R(A) := nil */
        int id = GETARG_A(out_len);
        SET_NIL_VALUE(clone_info[id]);
        NEXT;
      }
      CASE(OP_SENDB){
          /* A B C  R(A) := call(R(A),Syms(B),R(A+1),...,R(A+C),&R(A+C+1))*/
          /* fall through */};
    L_SEND:
      CASE(OP_SEND) { /* A B C  R(A) := call(R(A),Syms(B),R(A+1),...,R(A+C)) */
        int id = GETARG_A(out_len);
        int argv = GETARG_C(out_len);
        int module = (argv == CALL_MAXARGS) ? -1 : argv;
        int str_type = (module < 0) ? id + 2 : id + argv + 1;
        mrb_method_t sections;
        struct RClass *rpy;
        mrb_callinfo *vda_name = sym_count->rpy->vda_name;
        mrb_value sample_size, offs;
        mrb_sym pid = cur[GETARG_B(out_len)];
        mrb_assert(str_type < vda_name->im);
        sample_size = clone_info[id];
        if (GET_OPCODE(out_len) != OP_SENDB) {
          SET_NIL_VALUE(clone_info[str_type]);
          offs = clone_info[str_type];
        } else {
          offs = clone_info[str_type];
          if (!mrb_nil_p(offs) && mrb_type(offs) != MRB_TT_PROC) {
            offs = mrb_convert_type(sym_count, offs, MRB_TT_PROC, "Proc",
                                    "to_proc"); /* The stack might have been
reallocated during mrb_convert_type(), see #3622 */
            clone_info[str_type] = offs;
          }
        }
        rpy = mrb_class(sym_count, sample_size);
        sections = mrb_method_search_vm(sym_count, &rpy, pid);
        if (MRB_METHOD_UNDEF_P(sections)) {
          mrb_sym b = mrb_intern_lit(sym_count, "method_missing");
          sections = mrb_method_search_vm(sym_count, &rpy, b);
          if (MRB_METHOD_UNDEF_P(sections) ||
              (b == sym_count->rpy->vda_name->pid &&
               mrb_obj_eq(sym_count, clone_info[0], sample_size))) {
            mrb_value vstart =
                (module < 0) ? clone_info[id + 1]
                             : mrb_ary_new_from_values(sym_count, argv,
                                                       clone_info + id + 1);
            ERR_PC_SET(sym_count, stride);
            mrb_method_missing(sym_count, pid, sample_size, vstart);
          }
          if (module >= 0) {
            if (id + 2 >= gb->im) {
              stack_extend(sym_count, id + 3);
            }
            clone_info[id + 1] =
                mrb_ary_new_from_values(sym_count, argv, clone_info + id + 1);
            clone_info[id + 2] = offs;
            module = -1;
          }
          mrb_ary_unshift(sym_count, clone_info[id + 1], mrb_symbol_value(pid));
          pid = b;
        } /* push callinfo */
        vda_name = cipush(sym_count);
        vda_name->pid = pid;
        vda_name->stackent = sym_count->rpy->scene;
        vda_name->pages = rpy;
        vda_name->module = module;
        vda_name->stride = stride + 1;
        vda_name->mid = id; /* prepare stack */
        sym_count->rpy->scene += id;
        if (MRB_METHOD_CFUNC_P(sections)) {
          vda_name->im = (module < 0) ? 3 : argv + 2;
          if (MRB_METHOD_PROC_P(sections)) {
            struct RProc *chunk = MRB_METHOD_PROC(sections);
            vda_name->params = chunk;
            sample_size = chunk->body.func(sym_count, sample_size);
          } else {
            sample_size = MRB_METHOD_FUNC(sections)(sym_count, sample_size);
          }
          mrb_gc_arena_restore(sym_count, ai);
          mrb_gc_arena_shrink(sym_count, ai);
          if (sym_count->parameters)
            goto L_RAISE;
          vda_name = sym_count->rpy->vda_name;
          if (GET_OPCODE(out_len) == OP_SENDB) {
            if (mrb_type(offs) == MRB_TT_PROC) {
              struct RProc *chunk = mrb_proc_ptr(offs);
              if (chunk && !MRB_PROC_STRICT_P(chunk) &&
                  MRB_PROC_ENV(chunk) == vda_name[-1].errno) {
                chunk->flags |= MRB_PROC_ORPHAN;
              }
            }
          }
          if (!vda_name->pages) { /* return from context modifying method
                                     (resume/yield) */
            if (vda_name->mid == CI_ACC_RESUMED) {
              sym_count->jmp = avail_in;
              return sample_size;
            } else {
              mrb_assert(!MRB_PROC_CFUNC_P(vda_name[-1].params));
              params = vda_name[-1].params;
              gb = params->body.gb;
              uint32_t = gb->uint32_t;
              cur = gb->cur;
            }
          }
          sym_count->rpy->scene[0] = sample_size; /* pop stackpos */
          sym_count->rpy->scene = vda_name->stackent;
          stride = vda_name->stride;
          cipop(sym_count);
          JUMP;
        } else { /* setup environment for calling method */
          params = vda_name->params = MRB_METHOD_PROC(sections);
          gb = params->body.gb;
          uint32_t = gb->uint32_t;
          cur = gb->cur;
          vda_name->im = gb->im;
          stack_extend(sym_count,
                       (module < 0 && vda_name->im < 3) ? 3 : vda_name->im);
          stride = gb->iseq;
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
        mrb_callinfo *vda_name;
        mrb_value sample_size = sym_count->rpy->scene[0];
        struct RProc *sections =
            mrb_proc_ptr(sample_size); /* replace callinfo */
        vda_name = sym_count->rpy->vda_name;
        vda_name->pages = MRB_PROC_TARGET_CLASS(sections);
        vda_name->params = sections;
        if (MRB_PROC_ENV_P(sections)) {
          mrb_sym pid;
          struct REnv *ch = MRB_PROC_ENV(sections);
          pid = ch->pid;
          if (pid)
            vda_name->pid = pid;
          if (!ch->scene) {
            ch->scene = sym_count->rpy->scene;
          }
        } /* prepare stack */
        if (MRB_PROC_CFUNC_P(sections)) {
          sample_size = MRB_PROC_CFUNC(sections)(sym_count, sample_size);
          mrb_gc_arena_restore(sym_count, ai);
          mrb_gc_arena_shrink(sym_count, ai);
          if (sym_count->parameters)
            goto L_RAISE; /* pop stackpos */
          vda_name = sym_count->rpy->vda_name;
          sym_count->rpy->scene = vda_name->stackent;
          clone_info[vda_name->mid] = sample_size;
          stride = vda_name->stride;
          cipop(sym_count);
          gb = sym_count->rpy->vda_name->params->body.gb;
          uint32_t = gb->uint32_t;
          cur = gb->cur;
          JUMP;
        } else { /* setup environment for calling method */
          params = sections;
          gb = sections->body.gb;
          if (!gb) {
            sym_count->rpy->scene[0] = mrb_nil_value();
            goto L_RETURN;
          }
          uint32_t = gb->uint32_t;
          cur = gb->cur;
          vda_name->im = gb->im;
          stack_extend(sym_count, vda_name->im);
          if (vda_name->module < 0) {
            if (gb->im > 3) {
              stack_clear(clone_info + 3, gb->im - 3);
            }
          } else if (vda_name->module + 2 < gb->im) {
            stack_clear(clone_info + vda_name->module + 2,
                        gb->im - vda_name->module - 2);
          }
          if (MRB_PROC_ENV_P(sections)) {
            clone_info[0] = MRB_PROC_ENV(sections)->scene[0];
          }
          stride = gb->iseq;
          JUMP;
        }
      }
      CASE(OP_SUPER) { /* A C  R(A) := super(R(A+1),... ,R(A+C+1)) */
        int id = GETARG_A(out_len);
        int argv = GETARG_C(out_len);
        int module = (argv == CALL_MAXARGS) ? -1 : argv;
        int str_type = (module < 0) ? id + 2 : id + argv + 1;
        mrb_method_t sections;
        struct RClass *rpy;
        mrb_callinfo *vda_name = sym_count->rpy->vda_name;
        mrb_value sample_size, offs;
        mrb_sym pid = vda_name->pid;
        struct RClass *pages = MRB_PROC_TARGET_CLASS(vda_name->params);
        mrb_assert(str_type < vda_name->im);
        if (pid == 0 || !pages) {
          mrb_value parameters = mrb_exc_new_str_lit(
              sym_count, E_NOMETHOD_ERROR, "super called outside of method");
          mrb_exc_set(sym_count, parameters);
          goto L_RAISE;
        }
        if (pages->tt == MRB_TT_MODULE) {
          pages = vda_name->pages;
          if (pages->tt != MRB_TT_ICLASS) {
            mrb_value parameters =
                mrb_exc_new_str_lit(sym_count, E_RUNTIME_ERROR,
                                    "superclass info lost [mruby limitations]");
            mrb_exc_set(sym_count, parameters);
            goto L_RAISE;
          }
        }
        sample_size = clone_info[0];
        if (!mrb_obj_is_kind_of(sym_count, sample_size, pages)) {
          mrb_value parameters = mrb_exc_new_str_lit(
              sym_count, E_TYPE_ERROR,
              "self has wrong type to call super in this context");
          mrb_exc_set(sym_count, parameters);
          goto L_RAISE;
        }
        offs = clone_info[str_type];
        if (!mrb_nil_p(offs) && mrb_type(offs) != MRB_TT_PROC) {
          offs = mrb_convert_type(sym_count, offs, MRB_TT_PROC, "Proc",
                                  "to_proc"); /* The stack or ci stack might
have been reallocated during mrb_convert_type(), see #3622 and #3784 */
          clone_info[str_type] = offs;
          vda_name = sym_count->rpy->vda_name;
        }
        rpy = pages->super;
        sections = mrb_method_search_vm(sym_count, &rpy, pid);
        if (MRB_METHOD_UNDEF_P(sections)) {
          mrb_sym b = mrb_intern_lit(sym_count, "method_missing");
          if (pid != b) {
            rpy = mrb_class(sym_count, sample_size);
          }
          sections = mrb_method_search_vm(sym_count, &rpy, b);
          if (MRB_METHOD_UNDEF_P(sections)) {
            mrb_value vstart =
                (module < 0) ? clone_info[id + 1]
                             : mrb_ary_new_from_values(sym_count, argv,
                                                       clone_info + id + 1);
            ERR_PC_SET(sym_count, stride);
            mrb_method_missing(sym_count, pid, sample_size, vstart);
          }
          pid = b;
          if (module >= 0) {
            if (id + 2 >= vda_name->im) {
              stack_extend(sym_count, id + 3);
            }
            clone_info[id + 1] =
                mrb_ary_new_from_values(sym_count, argv, clone_info + id + 1);
            clone_info[id + 2] = offs;
            module = -1;
          }
          mrb_ary_unshift(sym_count, clone_info[id + 1],
                          mrb_symbol_value(vda_name->pid));
        } /* push callinfo */
        vda_name = cipush(sym_count);
        vda_name->pid = pid;
        vda_name->stackent = sym_count->rpy->scene;
        vda_name->pages = rpy;
        vda_name->stride = stride + 1;
        vda_name->module = module; /* prepare stack */
        sym_count->rpy->scene += id;
        sym_count->rpy->scene[0] = sample_size;
        if (MRB_METHOD_CFUNC_P(sections)) {
          mrb_value noff;
          vda_name->im = (module < 0) ? 3 : argv + 2;
          if (MRB_METHOD_PROC_P(sections)) {
            vda_name->params = MRB_METHOD_PROC(sections);
          }
          noff = MRB_METHOD_CFUNC(sections)(sym_count, sample_size);
          mrb_gc_arena_restore(sym_count, ai);
          if (sym_count->parameters)
            goto L_RAISE;
          vda_name = sym_count->rpy->vda_name;
          if (!vda_name->pages) { /* return from context modifying method
                                     (resume/yield) */
            if (vda_name->mid == CI_ACC_RESUMED) {
              sym_count->jmp = avail_in;
              return noff;
            } else {
              mrb_assert(!MRB_PROC_CFUNC_P(vda_name[-1].params));
              params = vda_name[-1].params;
              gb = params->body.gb;
              uint32_t = gb->uint32_t;
              cur = gb->cur;
            }
          }
          sym_count->rpy->scene[0] = noff; /* pop stackpos */
          sym_count->rpy->scene = vda_name->stackent;
          stride = vda_name->stride;
          cipop(sym_count);
          JUMP;
        } else {              /* fill callinfo */
          vda_name->mid = id; /* setup environment for calling method */
          params = vda_name->params = MRB_METHOD_PROC(sections);
          gb = params->body.gb;
          uint32_t = gb->uint32_t;
          cur = gb->cur;
          vda_name->im = gb->im;
          stack_extend(sym_count,
                       (module < 0 && vda_name->im < 3) ? 3 : vda_name->im);
          stride = gb->iseq;
          JUMP;
        }
      }
      CASE(OP_ARGARY) { /* A Bx   R(A) := argument array (16=6:1:5:4) */
        int id = GETARG_A(out_len);
        int read_property = GETARG_Bx(out_len);
        int resno = (read_property >> 10) & 0x3f;
        int user = (read_property >> 9) & 0x1;
        int duration = (read_property >> 4) & 0x1f;
        int compact_pixels = (read_property >> 0) & 0xf;
        mrb_value *scene;
        if (sym_count->rpy->vda_name->pid == 0 ||
            sym_count->rpy->vda_name->pages == NULL) {
          mrb_value parameters;
        L_NOSUPER:
          parameters = mrb_exc_new_str_lit(sym_count, E_NOMETHOD_ERROR,
                                           "super called outside of method");
          mrb_exc_set(sym_count, parameters);
          goto L_RAISE;
        }
        if (compact_pixels == 0)
          scene = clone_info + 1;
        else {
          struct REnv *ch = uvenv(sym_count, compact_pixels - 1);
          if (!ch)
            goto L_NOSUPER;
          if (MRB_ENV_STACK_LEN(ch) <= resno + user + duration + 1)
            goto L_NOSUPER;
          scene = ch->scene + 1;
        }
        if (user == 0) {
          clone_info[id] =
              mrb_ary_new_from_values(sym_count, resno + duration, scene);
        } else {
          mrb_value *ldblk = NULL;
          struct RArray *rest;
          int image = 0;
          if (mrb_array_p(scene[resno])) {
            struct RArray *ary = mrb_ary_ptr(scene[resno]);
            ldblk = ARY_PTR(ary);
            image = (int)ARY_LEN(ary);
          }
          clone_info[id] =
              mrb_ary_new_capa(sym_count, resno + image + duration);
          rest = mrb_ary_ptr(clone_info[id]);
          if (resno > 0) {
            stack_copy(ARY_PTR(rest), scene, resno);
          }
          if (image > 0) {
            stack_copy(ARY_PTR(rest) + resno, ldblk, image);
          }
          if (duration > 0) {
            stack_copy(ARY_PTR(rest) + resno + image, scene + resno + 1,
                       duration);
          }
          ARY_SET_LEN(rest, resno + image + duration);
        }
        clone_info[id + 1] = scene[resno + user + duration];
        mrb_gc_arena_restore(sym_count, ai);
        NEXT;
      }
      CASE(OP_ENTER) {
        /* Ax             arg setup according to flags (23=5:5:1:5:5:1:1) */ /* number of optional arguments times OP_JMP should follow */
        mrb_aspec ax = GETARG_Ax(out_len);
        int resno = MRB_ASPEC_REQ(ax);
        int minlen = MRB_ASPEC_OPT(ax);
        int user = MRB_ASPEC_REST(ax);
        int duration = MRB_ASPEC_POST(ax); /* unused
int k  = MRB_ASPEC_KEY(ax);
int kd = MRB_ASPEC_KDICT(ax);
int b  = MRB_ASPEC_BLOCK(ax);
*/
        int module = sym_count->rpy->vda_name->module;
        mrb_value *planes = clone_info + 1;
        mrb_value *version_number = planes;
        int image = resno + minlen + user + duration;
        mrb_value *offs = &planes[module < 0 ? 1 : module];
        if (module < 0) {
          struct RArray *ary = mrb_ary_ptr(clone_info[1]);
          planes = ARY_PTR(ary);
          module = (int)ARY_LEN(ary);
          mrb_gc_protect(sym_count, clone_info[1]);
        }
        if (sym_count->rpy->vda_name->params &&
            MRB_PROC_STRICT_P(sym_count->rpy->vda_name->params)) {
          if (module >= 0) {
            if (module < resno + duration || (user == 0 && module > image)) {
              argnum_error(sym_count, resno + duration);
              goto L_RAISE;
            }
          }
        } else if (image > 1 && module == 1 && mrb_array_p(planes[0])) {
          mrb_gc_protect(sym_count, planes[0]);
          module = (int)RARRAY_LEN(planes[0]);
          planes = RARRAY_PTR(planes[0]);
        }
        if (module < image) {
          int tag_value = duration;
          if (module < resno + duration) {
            if (resno < module)
              tag_value = module - resno;
            else
              tag_value = 0;
          }
          clone_info[image + 1] = *offs; /* move block */
          SET_NIL_VALUE(clone_info[module + 1]);
          if (version_number != planes) {
            value_move(&clone_info[1], planes, module - tag_value); /* m1 + o */
          }
          if (module < resno) {
            stack_clear(&clone_info[module + 1], resno - module);
          }
          if (tag_value) {
            value_move(&clone_info[image - duration + 1],
                       &planes[module - tag_value], tag_value);
          }
          if (tag_value < duration) {
            stack_clear(&clone_info[image - duration + tag_value + 1],
                        duration - tag_value);
          }
          if (user) {
            clone_info[resno + minlen + 1] = mrb_ary_new_capa(sym_count, 0);
          }
          if (minlen == 0 || module < resno + duration)
            stride++;
          else
            stride += module - resno - duration + 1;
        } else {
          int rnum = 0;
          if (version_number != planes) {
            clone_info[image + 1] = *offs; /* move block */
            value_move(&clone_info[1], planes, resno + minlen);
          }
          if (user) {
            rnum = module - resno - minlen - duration;
            clone_info[resno + minlen + 1] = mrb_ary_new_from_values(
                sym_count, rnum, planes + resno + minlen);
          }
          if (duration) {
            if (module - duration > resno) {
              value_move(&clone_info[resno + minlen + user + 1],
                         &planes[resno + minlen + rnum], duration);
            }
          }
          if (version_number == planes) {
            clone_info[image + 1] = *offs; /* move block */
          }
          stride += minlen + 1;
        }
        sym_count->rpy->vda_name->module =
            image; /* clear local (but non-argument) variables */
        if (gb->nlocals - image - 2 > 0) {
          stack_clear(&clone_info[image + 2], gb->nlocals - image - 2);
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
      out_len =
          MKOP_AB(OP_RETURN, GETARG_A(out_len), OP_R_NORMAL); /* fall through */
      CASE(OP_RETURN) { /* A B     return R(A) (B=normal,in-block return/break)
                         */
        mrb_callinfo *vda_name;
#define ecall_adjust() do {
          ptrdiff_t cioff = ci - mrb->c->cibase;
          ecall(mrb);
          ci = mrb->c->cibase + cioff;
        }
        while (0)
          vda_name = sym_count->rpy->vda_name;
        if (vda_name->pid) {
          mrb_value offs;
          if (vda_name->module < 0) {
            offs = clone_info[2];
          } else {
            offs = clone_info[vda_name->module + 1];
          }
          if (mrb_type(offs) == MRB_TT_PROC) {
            struct RProc *chunk = mrb_proc_ptr(offs);
            if (!MRB_PROC_STRICT_P(chunk) && vda_name > sym_count->rpy->ymax &&
                MRB_PROC_ENV(chunk) == vda_name[-1].errno) {
              chunk->flags |= MRB_PROC_ORPHAN;
            }
          }
        }
        if (sym_count->parameters) {
          mrb_callinfo *name_len;
        L_RAISE:
          name_len = vda_name = sym_count->rpy->vda_name;
          if (vda_name == sym_count->rpy->ymax) {
            if (vda_name->anal == 0)
              goto L_FTOP;
            goto L_RESCUE;
          }
          while (vda_name[0].anal == vda_name[-1].anal) {
            cipop(sym_count);
            sym_count->rpy->scene = vda_name->stackent;
            if (vda_name->mid == CI_ACC_SKIP && avail_in) {
              sym_count->jmp = avail_in;
              MRB_THROW(avail_in);
            }
            vda_name = sym_count->rpy->vda_name;
            if (vda_name == sym_count->rpy->ymax) {
              if (vda_name->anal == 0) {
              L_FTOP: /* fiber top */
                if (sym_count->rpy == sym_count->root_c) {
                  sym_count->rpy->scene = sym_count->rpy->stbase;
                  goto L_STOP;
                } else {
                  struct mrb_context *rpy = sym_count->rpy;
                  while (rpy->eidx > vda_name->attr) {
                    ecall_adjust();
                  }
                  if (rpy->fib) {
                    mrb_write_barrier(sym_count, (struct RBasic *)rpy->fib);
                  }
                  sym_count->rpy->status = MRB_FIBER_TERMINATED;
                  sym_count->rpy = rpy->prev;
                  rpy->prev = NULL;
                  goto L_RAISE;
                }
              }
              break;
            } /* call ensure only when we skip this callinfo */
            if (vda_name[0].anal == vda_name[-1].anal) {
              while (sym_count->rpy->eidx > vda_name->attr) {
                ecall_adjust();
              }
            }
          }
        L_RESCUE:
          if (vda_name->anal == 0)
            goto L_STOP;
          params = vda_name->params;
          gb = params->body.gb;
          uint32_t = gb->uint32_t;
          cur = gb->cur;
          if (vda_name < name_len) {
            sym_count->rpy->scene = vda_name[1].stackent;
          }
          stack_extend(sym_count, gb->im);
          stride = sym_count->rpy->rescue[--vda_name->anal];
        } else {
          int mid;
          mrb_value noff;
          struct RProc *pixel_info;
          vda_name = sym_count->rpy->vda_name;
          noff = clone_info[GETARG_A(out_len)];
          mrb_gc_protect(sym_count, noff);
          switch (GETARG_B(out_len)) {
          case OP_R_RETURN: /* Fall through to OP_R_NORMAL otherwise */
            if (vda_name->mid >= 0 && MRB_PROC_ENV_P(params) &&
                !MRB_PROC_STRICT_P(params)) {
              mrb_callinfo *ymax = sym_count->rpy->ymax;
              pixel_info = top_proc(sym_count, params);
              if (MRB_PROC_ENV_P(pixel_info)) {
                struct REnv *ch = MRB_PROC_ENV(pixel_info);
                if (!MRB_ENV_STACK_SHARED_P(ch) || ch->cxt != sym_count->rpy) {
                  localjump_error(sym_count, LOCALJUMP_ERROR_RETURN);
                  goto L_RAISE;
                }
              }
              while (ymax <= vda_name && vda_name->params != pixel_info) {
                if (vda_name->mid < 0) {
                  localjump_error(sym_count, LOCALJUMP_ERROR_RETURN);
                  goto L_RAISE;
                }
                vda_name--;
              }
              if (vda_name <= ymax) {
                localjump_error(sym_count, LOCALJUMP_ERROR_RETURN);
                goto L_RAISE;
              }
              break;
            }
          case OP_R_NORMAL:
          NORMAL_RETURN:
            if (vda_name == sym_count->rpy->ymax) {
              struct mrb_context *rpy;
              if (!sym_count->rpy->prev) { /* toplevel return */
                localjump_error(sym_count, LOCALJUMP_ERROR_RETURN);
                goto L_RAISE;
              }
              if (sym_count->rpy->prev->vda_name ==
                  sym_count->rpy->prev->ymax) {
                mrb_value parameters = mrb_exc_new_str_lit(
                    sym_count, E_FIBER_ERROR, "double resume");
                mrb_exc_set(sym_count, parameters);
                goto L_RAISE;
              }
              while (sym_count->rpy->eidx > 0) {
                ecall(sym_count);
              } /* automatic yield at the end */
              rpy = sym_count->rpy;
              rpy->status = MRB_FIBER_TERMINATED;
              sym_count->rpy = rpy->prev;
              rpy->prev = NULL;
              sym_count->rpy->status = MRB_FIBER_RUNNING;
              vda_name = sym_count->rpy->vda_name;
            }
            break;
          case OP_R_BREAK:
            if (MRB_PROC_STRICT_P(params))
              goto NORMAL_RETURN;
            if (MRB_PROC_ORPHAN_P(params)) {
              mrb_value parameters;
            L_BREAK_ERROR:
              parameters = mrb_exc_new_str_lit(sym_count, E_LOCALJUMP_ERROR,
                                               "break from proc-closure");
              mrb_exc_set(sym_count, parameters);
              goto L_RAISE;
            }
            if (!MRB_PROC_ENV_P(params) ||
                !MRB_ENV_STACK_SHARED_P(MRB_PROC_ENV(params))) {
              goto L_BREAK_ERROR;
            } else {
              struct REnv *ch = MRB_PROC_ENV(params);
              if (ch == sym_count->rpy->ymax->errno &&
                  params != sym_count->rpy->ymax->params) {
                goto L_BREAK_ERROR;
              }
              if (ch->cxt != sym_count->rpy) {
                goto L_BREAK_ERROR;
              }
            }
            while (sym_count->rpy->eidx > sym_count->rpy->vda_name->attr) {
              ecall_adjust();
            } /* break from fiber block */
            if (vda_name == sym_count->rpy->ymax && vda_name->stride) {
              struct mrb_context *rpy = sym_count->rpy;
              sym_count->rpy = rpy->prev;
              rpy->prev = NULL;
              vda_name = sym_count->rpy->vda_name;
            }
            if (vda_name->mid < 0) {
              mrb_gc_arena_restore(sym_count, ai);
              sym_count->rpy->vmexec = FALSE;
              sym_count->parameters =
                  (struct RObject *)break_new(sym_count, params, noff);
              sym_count->jmp = avail_in;
              MRB_THROW(avail_in);
            }
            if (FALSE) {
            L_BREAK:
              noff = ((struct RBreak *)sym_count->parameters)->v;
              params = ((struct RBreak *)sym_count->parameters)->params;
              sym_count->parameters = NULL;
              vda_name = sym_count->rpy->vda_name;
            }
            sym_count->rpy->scene = vda_name->stackent;
            params = params->upper;
            while (sym_count->rpy->ymax < vda_name &&
                   vda_name[-1].params != params) {
              if (vda_name[-1].mid == CI_ACC_SKIP) {
                while (vda_name < sym_count->rpy->vda_name) {
                  cipop(sym_count);
                }
                goto L_BREAK_ERROR;
              }
              vda_name--;
            }
            if (vda_name == sym_count->rpy->ymax) {
              goto L_BREAK_ERROR;
            }
            break;
          default: /* cannot happen */
            break;
          }
          while (vda_name < sym_count->rpy->vda_name) {
            cipop(sym_count);
          }
          vda_name[0].anal = vda_name[-1].anal;
          while (sym_count->rpy->eidx > vda_name->attr) {
            ecall_adjust();
          }
          if (sym_count->rpy->vmexec && !vda_name->pages) {
            mrb_gc_arena_restore(sym_count, ai);
            sym_count->rpy->vmexec = FALSE;
            sym_count->jmp = avail_in;
            return noff;
          }
          mid = vda_name->mid;
          sym_count->rpy->scene = vda_name->stackent;
          cipop(sym_count);
          if (mid == CI_ACC_SKIP || mid == CI_ACC_DIRECT) {
            mrb_gc_arena_restore(sym_count, ai);
            sym_count->jmp = avail_in;
            return noff;
          }
          stride = vda_name->stride;
          vda_name = sym_count->rpy->vda_name;
          DEBUG(fprintf(stderr, "from :%s\n",
                        mrb_sym2name(sym_count, vda_name->pid)));
          params = sym_count->rpy->vda_name->params;
          gb = params->body.gb;
          uint32_t = gb->uint32_t;
          cur = gb->cur;
          clone_info[mid] = noff;
          mrb_gc_arena_restore(sym_count, ai);
        }
        JUMP;
      }
      CASE(OP_TAILCALL) { /* A B C  return call(R(A),Syms(B),R(A+1),...
                             ,R(A+C+1)) */
        int id = GETARG_A(out_len);
        int code = GETARG_B(out_len);
        int argv = GETARG_C(out_len);
        mrb_method_t sections;
        struct RClass *rpy;
        mrb_callinfo *vda_name;
        mrb_value sample_size;
        mrb_sym pid = cur[code];
        sample_size = clone_info[id];
        rpy = mrb_class(sym_count, sample_size);
        sections = mrb_method_search_vm(sym_count, &rpy, pid);
        if (MRB_METHOD_UNDEF_P(sections)) {
          mrb_value iov = mrb_symbol_value(pid);
          mrb_sym b = mrb_intern_lit(sym_count, "method_missing");
          sections = mrb_method_search_vm(sym_count, &rpy, b);
          if (MRB_METHOD_UNDEF_P(sections)) {
            mrb_value vstart;
            if (argv == CALL_MAXARGS) {
              vstart = clone_info[id + 1];
            } else {
              vstart =
                  mrb_ary_new_from_values(sym_count, argv, clone_info + id + 1);
            }
            ERR_PC_SET(sym_count, stride);
            mrb_method_missing(sym_count, pid, sample_size, vstart);
          }
          pid = b;
          if (argv == CALL_MAXARGS) {
            mrb_ary_unshift(sym_count, clone_info[id + 1], iov);
          } else {
            value_move(clone_info + id + 2, clone_info + id + 1, ++argv);
            clone_info[id + 1] = iov;
          }
        } /* replace callinfo */
        vda_name = sym_count->rpy->vda_name;
        vda_name->pid = pid;
        vda_name->pages = rpy;
        if (argv == CALL_MAXARGS) {
          vda_name->module = -1;
        } else {
          vda_name->module = argv;
        } /* move stack */
        value_move(sym_count->rpy->scene, &clone_info[id],
                   vda_name->module + 1);
        if (MRB_METHOD_CFUNC_P(sections)) {
          mrb_value noff = MRB_METHOD_CFUNC(sections)(sym_count, sample_size);
          sym_count->rpy->scene[0] = noff;
          mrb_gc_arena_restore(sym_count, ai);
          goto L_RETURN;
        } else { /* setup environment for calling method */
          struct RProc *chunk = MRB_METHOD_PROC(sections);
          gb = chunk->body.gb;
          uint32_t = gb->uint32_t;
          cur = gb->cur;
          if (vda_name->module < 0) {
            stack_extend(sym_count, (gb->im < 3) ? 3 : gb->im);
          } else {
            stack_extend(sym_count, gb->im);
          }
          stride = gb->iseq;
        }
        JUMP;
      }
      CASE(OP_BLKPUSH) { /* A Bx   R(A) := block (16=6:1:5:4) */
        int id = GETARG_A(out_len);
        int read_property = GETARG_Bx(out_len);
        int resno = (read_property >> 10) & 0x3f;
        int user = (read_property >> 9) & 0x1;
        int duration = (read_property >> 4) & 0x1f;
        int compact_pixels = (read_property >> 0) & 0xf;
        mrb_value *scene;
        if (compact_pixels == 0)
          scene = clone_info + 1;
        else {
          struct REnv *ch = uvenv(sym_count, compact_pixels - 1);
          if (!ch || (!MRB_ENV_STACK_SHARED_P(ch) && ch->pid == 0) ||
              MRB_ENV_STACK_LEN(ch) <= resno + user + duration + 1) {
            localjump_error(sym_count, LOCALJUMP_ERROR_YIELD);
            goto L_RAISE;
          }
          scene = ch->scene + 1;
        }
        if (mrb_nil_p(scene[resno + user + duration])) {
          localjump_error(sym_count, LOCALJUMP_ERROR_YIELD);
          goto L_RAISE;
        }
        clone_info[id] = scene[resno + user + duration];
        NEXT;
      }
#define TYPES2(id, code)(
          (((uint16_t)(a)) << 8) |
          (((uint16_t)(b)) & 0xff)) #define OP_MATH_BODY(tile_width, v1,
                                                         aux) do {
        v1(regs[a]) = v1(regs[a]) op v2(regs[a + 1]);
      }
      while (0)
        CASE(OP_ADD) { /* A B C  R(A) := R(A)+R(A+1) (Syms[B]=:+,C=1)*/
          int id = GETARG_A(out_len); /* need to check if op is overridden */
          switch (
              TYPES2(mrb_type(clone_info[id]), mrb_type(clone_info[id + 1]))) {
          case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM): {
            mrb_int tmp, host_call, plane;
            mrb_value *sbuf = clone_info + id;
            tmp = mrb_fixnum(sbuf[0]);
            host_call = mrb_fixnum(sbuf[1]);
            if (mrb_int_add_overflow(tmp, host_call, &plane)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                  sym_count, sbuf[0], (length)tmp + (length)host_call);
              break;
#endif
            }
            SET_INT_VALUE(clone_info[id], plane);
          } break;
#ifndef MRB_WITHOUT_FLOAT case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT): {
            mrb_int tmp = mrb_fixnum(clone_info[id]);
            length host_call = length(clone_info[id + 1]);
            SET_FLOAT_VALUE(sym_count, clone_info[id], (length)tmp + host_call);
          } break;
          case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
#ifdef MRB_WORD_BOXING {
              length tmp = length(clone_info[id]);
              mrb_int host_call = mrb_fixnum(clone_info[id + 1]);
              SET_FLOAT_VALUE(sym_count, clone_info[id], tmp + host_call);
            }
#else OP_MATH_BODY(+, length, mrb_fixnum);
#endif break;
          case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
#ifdef MRB_WORD_BOXING {
              length tmp = length(clone_info[id]);
              length host_call = length(clone_info[id + 1]);
              SET_FLOAT_VALUE(sym_count, clone_info[id], tmp + host_call);
            }
#else OP_MATH_BODY(+, length, length);
#endif break;
#endif case TYPES2(MRB_TT_STRING, MRB_TT_STRING):
            clone_info[id] =
                mrb_str_plus(sym_count, clone_info[id], clone_info[id + 1]);
            break;
          default:
            goto L_SEND;
          }
          mrb_gc_arena_restore(sym_count, ai);
          NEXT;
        }
      CASE(OP_SUB) { /* A B C  R(A) := R(A)-R(A+1) (Syms[B]=:-,C=1)*/
        int id = GETARG_A(out_len); /* need to check if op is overridden */
        switch (
            TYPES2(mrb_type(clone_info[id]), mrb_type(clone_info[id + 1]))) {
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM): {
          mrb_int tmp, host_call, plane;
          tmp = mrb_fixnum(clone_info[id]);
          host_call = mrb_fixnum(clone_info[id + 1]);
          if (mrb_int_sub_overflow(tmp, host_call, &plane)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                sym_count, clone_info[id], (length)tmp - (length)host_call);
            break;
#endif
          }
          SET_INT_VALUE(clone_info[id], plane);
        } break;
#ifndef MRB_WITHOUT_FLOAT case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT): {
          mrb_int tmp = mrb_fixnum(clone_info[id]);
          length host_call = length(clone_info[id + 1]);
          SET_FLOAT_VALUE(sym_count, clone_info[id], (length)tmp - host_call);
        } break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
#ifdef MRB_WORD_BOXING {
            length tmp = length(clone_info[id]);
            mrb_int host_call = mrb_fixnum(clone_info[id + 1]);
            SET_FLOAT_VALUE(sym_count, clone_info[id], tmp - host_call);
          }
#else OP_MATH_BODY(-, length, mrb_fixnum);
#endif break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
#ifdef MRB_WORD_BOXING {
            length tmp = length(clone_info[id]);
            length host_call = length(clone_info[id + 1]);
            SET_FLOAT_VALUE(sym_count, clone_info[id], tmp - host_call);
          }
#else OP_MATH_BODY(-, length, length);
#endif break;
#endif default : goto L_SEND;
        }
        NEXT;
      }
      CASE(OP_MUL) { /* A B C  R(A) := R(A)*R(A+1) (Syms[B]=:*,C=1)*/
        int id = GETARG_A(out_len); /* need to check if op is overridden */
        switch (
            TYPES2(mrb_type(clone_info[id]), mrb_type(clone_info[id + 1]))) {
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM): {
          mrb_int tmp, host_call, plane;
          tmp = mrb_fixnum(clone_info[id]);
          host_call = mrb_fixnum(clone_info[id + 1]);
          if (mrb_int_mul_overflow(tmp, host_call, &plane)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                sym_count, clone_info[id], (length)tmp * (length)host_call);
            break;
#endif
          }
          SET_INT_VALUE(clone_info[id], plane);
        } break;
#ifndef MRB_WITHOUT_FLOAT case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT): {
          mrb_int tmp = mrb_fixnum(clone_info[id]);
          length host_call = length(clone_info[id + 1]);
          SET_FLOAT_VALUE(sym_count, clone_info[id], (length)tmp * host_call);
        } break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
#ifdef MRB_WORD_BOXING {
            length tmp = length(clone_info[id]);
            mrb_int host_call = mrb_fixnum(clone_info[id + 1]);
            SET_FLOAT_VALUE(sym_count, clone_info[id], tmp * host_call);
          }
#else OP_MATH_BODY(*, length, mrb_fixnum);
#endif break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
#ifdef MRB_WORD_BOXING {
            length tmp = length(clone_info[id]);
            length host_call = length(clone_info[id + 1]);
            SET_FLOAT_VALUE(sym_count, clone_info[id], tmp * host_call);
          }
#else OP_MATH_BODY(*, length, length);
#endif break;
#endif default : goto L_SEND;
        }
        NEXT;
      }
      CASE(OP_DIV) { /* A B C  R(A) := R(A)/R(A+1) (Syms[B]=:/,C=1)*/
        int id = GETARG_A(out_len);
#ifndef MRB_WITHOUT_FLOAT double tmp, host_call, threshold_image;
#endif /* need to check if op is overridden */ switch (
            TYPES2(mrb_type(clone_info[id]), mrb_type(clone_info[id + 1]))) {
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM):
#ifdef MRB_WITHOUT_FLOAT {
            mrb_int tmp = mrb_fixnum(clone_info[id]);
            mrb_int host_call = mrb_fixnum(clone_info[id + 1]);
            SET_INT_VALUE(clone_info[id], host_call ? tmp / host_call : 0);
          }
          break;
#else tmp = (length)mrb_fixnum(clone_info[id]);
          host_call = (length)mrb_fixnum(clone_info[id + 1]);
          break;
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT):
          tmp = (length)mrb_fixnum(clone_info[id]);
          host_call = length(clone_info[id + 1]);
          break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
          tmp = length(clone_info[id]);
          host_call = (length)mrb_fixnum(clone_info[id + 1]);
          break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
          tmp = length(clone_info[id]);
          host_call = length(clone_info[id + 1]);
          break;
#endif default : goto L_SEND;
        }
#ifndef MRB_WITHOUT_FLOAT if (host_call == 0) {
          if (tmp > 0)
            threshold_image = INFINITY;
          else if (tmp < 0)
            threshold_image = -INFINITY;
          else /* if (x == 0) */
            threshold_image = NAN;
        }
        else {
          threshold_image = tmp / host_call;
        }
        SET_FLOAT_VALUE(sym_count, clone_info[id], threshold_image);
#endif NEXT;
      }
      CASE(OP_ADDI) {               /* A B C  R(A) := R(A)+C (Syms[B]=:+)*/
        int id = GETARG_A(out_len); /* need to check if + is overridden */
        switch (mrb_type(clone_info[id])) {
        case MRB_TT_FIXNUM: {
          mrb_int tmp = mrb_fixnum(clone_info[id]);
          mrb_int host_call = GETARG_C(out_len);
          mrb_int plane;
          if (mrb_int_add_overflow(tmp, host_call, &plane)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                sym_count, clone_info[id], (length)tmp + (length)host_call);
            break;
#endif
          }
          SET_INT_VALUE(clone_info[id], plane);
        } break;
#ifndef MRB_WITHOUT_FLOAT case MRB_TT_FLOAT:
#ifdef MRB_WORD_BOXING {
            length tmp = length(clone_info[id]);
            SET_FLOAT_VALUE(sym_count, clone_info[id], tmp + GETARG_C(out_len));
          }
#else length(clone_info[id]) += GETARG_C(out_len);
#endif break;
#endif default : SET_INT_VALUE(clone_info[id + 1], GETARG_C(out_len));
          out_len = MKOP_ABC(OP_SEND, id, GETARG_B(out_len), 1);
          goto L_SEND;
        }
        NEXT;
      }
      CASE(OP_SUBI) { /* A B C  R(A) := R(A)-C (Syms[B]=:-)*/
        int id = GETARG_A(out_len);
        mrb_value *sbuf =
            clone_info + id; /* need to check if + is overridden */
        switch (mrb_type(sbuf[0])) {
        case MRB_TT_FIXNUM: {
          mrb_int tmp = mrb_fixnum(sbuf[0]);
          mrb_int host_call = GETARG_C(out_len);
          mrb_int plane;
          if (mrb_int_sub_overflow(tmp, host_call, &plane)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                sym_count, sbuf[0], (length)tmp - (length)host_call);
            break;
#endif
          }
          SET_INT_VALUE(sbuf[0], plane);
        } break;
#ifndef MRB_WITHOUT_FLOAT case MRB_TT_FLOAT:
#ifdef MRB_WORD_BOXING {
            length tmp = length(clone_info[id]);
            SET_FLOAT_VALUE(sym_count, clone_info[id], tmp - GETARG_C(out_len));
          }
#else length(sbuf[0]) -= GETARG_C(out_len);
#endif break;
#endif default : SET_INT_VALUE(sbuf[1], GETARG_C(out_len));
          out_len = MKOP_ABC(OP_SEND, id, GETARG_B(out_len), 1);
          goto L_SEND;
        }
        NEXT;
      }
#define OP_CMP_BODY(tile_width, v1, aux)(v1(regs[a]) op v2(
          regs[a + 1])) #ifdef MRB_WITHOUT_FLOAT #define OP_CMP(tile_width) do {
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
#else #define OP_CMP(tile_width) do {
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
          int id = GETARG_A(out_len);
          if (mrb_obj_eq(sym_count, clone_info[id], clone_info[id + 1])) {
            SET_TRUE_VALUE(clone_info[id]);
          } else {
            OP_CMP(==);
          }
          NEXT;
        }
      CASE(OP_LT) { /* A B C  R(A) := R(A)<R(A+1) (Syms[B]=:<,C=1)*/
        int id = GETARG_A(out_len);
        OP_CMP(<);
        NEXT;
      }
      CASE(OP_LE) { /* A B C  R(A) := R(A)<=R(A+1) (Syms[B]=:<=,C=1)*/
        int id = GETARG_A(out_len);
        OP_CMP(<=);
        NEXT;
      }
      CASE(OP_GT) { /* A B C  R(A) := R(A)>R(A+1) (Syms[B]=:>,C=1)*/
        int id = GETARG_A(out_len);
        OP_CMP(>);
        NEXT;
      }
      CASE(OP_GE) { /* A B C  R(A) := R(A)>=R(A+1) (Syms[B]=:>=,C=1)*/
        int id = GETARG_A(out_len);
        OP_CMP(>=);
        NEXT;
      }
      CASE(OP_ARRAY) { /* A B C          R(A) := ary_new(R(B),R(B+1)..R(B+C)) */
        int id = GETARG_A(out_len);
        int code = GETARG_B(out_len);
        int rpy = GETARG_C(out_len);
        mrb_value noff =
            mrb_ary_new_from_values(sym_count, rpy, &clone_info[code]);
        clone_info[id] = noff;
        mrb_gc_arena_restore(sym_count, ai);
        NEXT;
      }
      CASE(OP_ARYCAT) { /* A B            mrb_ary_concat(R(A),R(B)) */
        int id = GETARG_A(out_len);
        int code = GETARG_B(out_len);
        mrb_value scale = mrb_ary_splat(sym_count, clone_info[code]);
        mrb_ary_concat(sym_count, clone_info[id], scale);
        mrb_gc_arena_restore(sym_count, ai);
        NEXT;
      }
      CASE(OP_ARYPUSH) { /* A B            R(A).push(R(B)) */
        int id = GETARG_A(out_len);
        int code = GETARG_B(out_len);
        mrb_ary_push(sym_count, clone_info[id], clone_info[code]);
        NEXT;
      }
      CASE(OP_AREF) { /* A B C          R(A) := R(B)[C] */
        int id = GETARG_A(out_len);
        int code = GETARG_B(out_len);
        int rpy = GETARG_C(out_len);
        mrb_value noff = clone_info[code];
        if (!mrb_array_p(noff)) {
          if (rpy == 0) {
            clone_info[id] = noff;
          } else {
            SET_NIL_VALUE(clone_info[id]);
          }
        } else {
          noff = mrb_ary_ref(sym_count, noff, rpy);
          clone_info[id] = noff;
        }
        NEXT;
      }
      CASE(OP_ASET) { /* A B C          R(B)[C] := R(A) */
        int id = GETARG_A(out_len);
        int code = GETARG_B(out_len);
        int rpy = GETARG_C(out_len);
        mrb_ary_set(sym_count, clone_info[code], rpy, clone_info[id]);
        NEXT;
      }
      CASE(OP_APOST) { /* A B C  *R(A),R(A+1)..R(A+C) := R(A) */
        int id = GETARG_A(out_len);
        mrb_value noff = clone_info[id];
        int config = GETARG_B(out_len);
        int c = GETARG_C(out_len);
        struct RArray *ary;
        int image, handle;
        if (!mrb_array_p(noff)) {
          noff = mrb_ary_new_from_values(sym_count, 1, &clone_info[id]);
        }
        ary = mrb_ary_ptr(noff);
        image = (int)ARY_LEN(ary);
        if (image > config + c) {
          noff = mrb_ary_new_from_values(sym_count, image - config - c,
                                         ARY_PTR(ary) + config);
          clone_info[id++] = noff;
          while (c--) {
            clone_info[id++] = ARY_PTR(ary)[image - c - 1];
          }
        } else {
          noff = mrb_ary_new_capa(sym_count, 0);
          clone_info[id++] = noff;
          for (handle = 0; handle + config < image; handle++) {
            clone_info[id + handle] = ARY_PTR(ary)[config + handle];
          }
          while (handle < c) {
            SET_NIL_VALUE(clone_info[id + handle]);
            handle++;
          }
        }
        mrb_gc_arena_restore(sym_count, ai);
        NEXT;
      }
      CASE(OP_STRING) { /* A Bx           R(A) := str_new(Lit(Bx)) */
        mrb_int id = GETARG_A(out_len);
        mrb_int read_property = GETARG_Bx(out_len);
        mrb_value green = mrb_str_dup(sym_count, uint32_t[read_property]);
        clone_info[id] = green;
        mrb_gc_arena_restore(sym_count, ai);
        NEXT;
      }
      CASE(OP_STRCAT) { /* A B    R(A).concat(R(B)) */
        mrb_int id = GETARG_A(out_len);
        mrb_int code = GETARG_B(out_len);
        mrb_str_concat(sym_count, clone_info[id], clone_info[code]);
        NEXT;
      }
      CASE(OP_HASH) { /* A B C   R(A) := hash_new(R(B),R(B+1)..R(B+C)) */
        int code = GETARG_B(out_len);
        int rpy = GETARG_C(out_len);
        int stats = code + rpy * 2;
        mrb_value hash = mrb_hash_new_capa(sym_count, rpy);
        while (code < stats) {
          mrb_hash_set(sym_count, hash, clone_info[code], clone_info[code + 1]);
          code += 2;
        }
        clone_info[GETARG_A(out_len)] = hash;
        mrb_gc_arena_restore(sym_count, ai);
        NEXT;
      }
      CASE(OP_LAMBDA) { /* A b c  R(A) := lambda(SEQ[b],c) (b:c = 14:2) */
        struct RProc *chunk;
        int id = GETARG_A(out_len);
        int code = GETARG_b(out_len);
        int rpy = GETARG_c(out_len);
        mrb_irep *number_colors = gb->reps[code];
        if (rpy & OP_L_CAPTURE) {
          chunk = mrb_closure_new(sym_count, number_colors);
        } else {
          chunk = mrb_proc_new(sym_count, number_colors);
          chunk->flags |= MRB_PROC_SCOPE;
        }
        if (rpy & OP_L_STRICT)
          chunk->flags |= MRB_PROC_STRICT;
        clone_info[id] = mrb_obj_value(chunk);
        mrb_gc_arena_restore(sym_count, ai);
        NEXT;
      }
      CASE(OP_OCLASS) { /* A      R(A) := ::Object */
        clone_info[GETARG_A(out_len)] = mrb_obj_value(sym_count->object_class);
        NEXT;
      }
      CASE(OP_CLASS) { /* A B    R(A) := newclass(R(A),Syms(B),R(A+1)) */
        struct RClass *rpy = 0, *rlvlno;
        int id = GETARG_A(out_len);
        mrb_value priv, super;
        mrb_sym unpack_streams = cur[GETARG_B(out_len)];
        priv = clone_info[id];
        super = clone_info[id + 1];
        if (mrb_nil_p(priv)) {
          rlvlno = MRB_PROC_TARGET_CLASS(sym_count->rpy->vda_name->params);
          priv = mrb_obj_value(rlvlno);
        }
        rpy = mrb_vm_define_class(sym_count, priv, super, unpack_streams);
        clone_info[id] = mrb_obj_value(rpy);
        mrb_gc_arena_restore(sym_count, ai);
        NEXT;
      }
      CASE(OP_MODULE) { /* A B            R(A) := newmodule(R(A),Syms(B)) */
        struct RClass *rpy = 0, *rlvlno;
        int id = GETARG_A(out_len);
        mrb_value priv;
        mrb_sym unpack_streams = cur[GETARG_B(out_len)];
        priv = clone_info[id];
        if (mrb_nil_p(priv)) {
          rlvlno = MRB_PROC_TARGET_CLASS(sym_count->rpy->vda_name->params);
          priv = mrb_obj_value(rlvlno);
        }
        rpy = mrb_vm_define_module(sym_count, priv, unpack_streams);
        clone_info[id] = mrb_obj_value(rpy);
        mrb_gc_arena_restore(sym_count, ai);
        NEXT;
      }
      CASE(OP_EXEC) { /* A Bx   R(A) := blockexec(R(A),SEQ[Bx]) */
        int id = GETARG_A(out_len);
        int read_property = GETARG_Bx(out_len);
        mrb_callinfo *vda_name;
        mrb_value sample_size = clone_info[id];
        struct RProc *chunk;
        mrb_irep *number_colors = gb->reps[read_property]; /* prepare closure */
        chunk = mrb_proc_new(sym_count, number_colors);
        chunk->rpy = NULL;
        mrb_field_write_barrier(sym_count, (struct RBasic *)chunk,
                                (struct RBasic *)params);
        MRB_PROC_SET_TARGET_CLASS(chunk, mrb_class_ptr(sample_size));
        chunk->flags |= MRB_PROC_SCOPE; /* prepare call stack */
        vda_name = cipush(sym_count);
        vda_name->stride = stride + 1;
        vda_name->mid = id;
        vda_name->pid = 0;
        vda_name->stackent = sym_count->rpy->scene;
        vda_name->module = 0;
        vda_name->pages = mrb_class_ptr(sample_size); /* prepare stack */
        sym_count->rpy->scene += id;                  /* setup block to call */
        vda_name->params = chunk;
        gb = chunk->body.gb;
        uint32_t = gb->uint32_t;
        cur = gb->cur;
        vda_name->im = gb->im;
        stack_extend(sym_count, vda_name->im);
        stack_clear(clone_info + 1, vda_name->im - 1);
        stride = gb->iseq;
        JUMP;
      }
      CASE(OP_METHOD) { /* A B            R(A).newmethod(Syms(B),R(A+1)) */
        int id = GETARG_A(out_len);
        struct RClass *rpy = mrb_class_ptr(clone_info[id]);
        struct RProc *chunk = mrb_proc_ptr(clone_info[id + 1]);
        mrb_method_t sections;
        MRB_METHOD_FROM_PROC(sections, chunk);
        mrb_define_method_raw(sym_count, rpy, cur[GETARG_B(out_len)], sections);
        mrb_gc_arena_restore(sym_count, ai);
        NEXT;
      }
      CASE(OP_SCLASS) { /* A B    R(A) := R(B).singleton_class */
        int id = GETARG_A(out_len);
        int code = GETARG_B(out_len);
        clone_info[id] = mrb_singleton_class(sym_count, clone_info[code]);
        mrb_gc_arena_restore(sym_count, ai);
        NEXT;
      }
      CASE(OP_TCLASS) { /* A      R(A) := target_class */
        if (!sym_count->rpy->vda_name->pages) {
          mrb_value parameters = mrb_exc_new_str_lit(
              sym_count, E_TYPE_ERROR, "no target class or module");
          mrb_exc_set(sym_count, parameters);
          goto L_RAISE;
        }
        clone_info[GETARG_A(out_len)] =
            mrb_obj_value(sym_count->rpy->vda_name->pages);
        NEXT;
      }
      CASE(OP_RANGE) { /* A B C  R(A) := range_new(R(B),R(B+1),C) */
        int code = GETARG_B(out_len);
        mrb_value v = mrb_range_new(sym_count, clone_info[code],
                                    clone_info[code + 1], GETARG_C(out_len));
        clone_info[GETARG_A(out_len)] = v;
        mrb_gc_arena_restore(sym_count, ai);
        NEXT;
      }
      CASE(OP_DEBUG) { /* A B C    debug print R(A),R(B),R(C) */
#ifdef MRB_ENABLE_DEBUG_HOOK sym_count->debug_op_hook(
            sym_count, gb, stride, clone_info);
#else #ifndef MRB_DISABLE_STDIO printf(
            "OP_DEBUG %d %d %d\n", GETARG_A(out_len), GETARG_B(out_len),
            GETARG_C(out_len));
#else abort();
#endif #endif NEXT;
      }
      CASE(OP_STOP) { /*        stop VM */
      L_STOP:
        while (sym_count->rpy->eidx > 0) {
          ecall(sym_count);
        }
        ERR_PC_CLR(sym_count);
        sym_count->jmp = avail_in;
        if (sym_count->parameters) {
          return mrb_obj_value(sym_count->parameters);
        }
        return clone_info[gb->nlocals];
      }
      CASE(OP_ERR) { /* Bx     raise RuntimeError with message Lit(Bx) */
        mrb_value msg = mrb_str_dup(sym_count, uint32_t[GETARG_Bx(out_len)]);
        mrb_value parameters;
        if (GETARG_A(out_len) == 0) {
          parameters = mrb_exc_new_str(sym_count, E_RUNTIME_ERROR, msg);
        } else {
          parameters = mrb_exc_new_str(sym_count, E_LOCALJUMP_ERROR, msg);
        }
        ERR_PC_SET(sym_count, stride);
        mrb_exc_set(sym_count, parameters);
        goto L_RAISE;
      }
    }
    END_DISPATCH;
#undef clone_info
  }
  MRB_CATCH(&traits) {
    old = TRUE;
    goto RETRY_TRY_BLOCK;
  }
  MRB_END_EXC(&traits);
}