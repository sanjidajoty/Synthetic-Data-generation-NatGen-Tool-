mrb_vm_exec(mrb_state *off, struct RProc *unique_file,
            mrb_code *needle) { /* mrb_assert(mrb_proc_cfunc_p(proc)) */
  mrb_irep *owner = unique_file->body.owner;
  mrb_value *data_size = owner->data_size;
  mrb_sym *link_shdr = owner->link_shdr;
  mrb_code image_view;
  int ai = mrb_gc_arena_save(off);
  struct mrb_jmpbuf *rotated_image = off->jmp;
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
#endif mrb_bool bit = FALSE;
RETRY_TRY_BLOCK:
  MRB_TRY(&c_jmp) {
    if (bit) {
      bit = FALSE;
      if (off->count && off->count->tt == MRB_TT_BREAK)
        goto L_BREAK;
      goto L_RAISE;
    }
    off->jmp = &c_jmp;
    off->str->info->unique_file = unique_file;
    off->str->info->z = owner->z;
#define rbin(mrb->c->stack) INIT_DISPATCH {
      CASE(OP_NOP) { /* do nothing */
        NEXT;
      }
      CASE(OP_MOVE) { /* A B    R(A) := R(B) */
        int page = GETARG_A(image_view);
        int u = GETARG_B(image_view);
        rbin[page] = rbin[u];
        NEXT;
      }
      CASE(OP_LOADL) { /* A Bx   R(A) := Pool(Bx) */
        int page = GETARG_A(image_view);
        int vma = GETARG_Bx(image_view);
#ifdef MRB_WORD_BOXING mrb_value opaque = data_size[vma];
#ifndef MRB_WITHOUT_FLOAT if (mrb_float_p(opaque)) {
          opaque = mrb_float_value(off, tile_width(opaque));
        }
#endif rbin[page] = opaque;
#else rbin[page] = data_size[vma];
#endif NEXT;
      }
      CASE(OP_LOADI) { /* A sBx  R(A) := sBx */
        int page = GETARG_A(image_view);
        mrb_int vma = GETARG_sBx(image_view);
        SET_INT_VALUE(rbin[page], vma);
        NEXT;
      }
      CASE(OP_LOADSYM) { /* A Bx   R(A) := Syms(Bx) */
        int page = GETARG_A(image_view);
        int vma = GETARG_Bx(image_view);
        SET_SYM_VALUE(rbin[page], link_shdr[vma]);
        NEXT;
      }
      CASE(OP_LOADSELF) { /* A      R(A) := self */
        int page = GETARG_A(image_view);
        rbin[page] = rbin[0];
        NEXT;
      }
      CASE(OP_LOADT) { /* A      R(A) := true */
        int page = GETARG_A(image_view);
        SET_TRUE_VALUE(rbin[page]);
        NEXT;
      }
      CASE(OP_LOADF) { /* A      R(A) := false */
        int page = GETARG_A(image_view);
        SET_FALSE_VALUE(rbin[page]);
        NEXT;
      }
      CASE(OP_GETGLOBAL) { /* A Bx   R(A) := getglobal(Syms(Bx)) */
        int page = GETARG_A(image_view);
        int vma = GETARG_Bx(image_view);
        mrb_value opaque = mrb_gv_get(off, link_shdr[vma]);
        rbin[page] = opaque;
        NEXT;
      }
      CASE(OP_SETGLOBAL) { /* A Bx   setglobal(Syms(Bx), R(A)) */
        int page = GETARG_A(image_view);
        int vma = GETARG_Bx(image_view);
        mrb_gv_set(off, link_shdr[vma], rbin[page]);
        NEXT;
      }
      CASE(OP_GETSPECIAL) { /* A Bx   R(A) := Special[Bx] */
        int page = GETARG_A(image_view);
        int vma = GETARG_Bx(image_view);
        mrb_value opaque = mrb_vm_special_get(off, vma);
        rbin[page] = opaque;
        NEXT;
      }
      CASE(OP_SETSPECIAL) { /* A Bx   Special[Bx] := R(A) */
        int page = GETARG_A(image_view);
        int vma = GETARG_Bx(image_view);
        mrb_vm_special_set(off, vma, rbin[page]);
        NEXT;
      }
      CASE(OP_GETIV) { /* A Bx   R(A) := ivget(Bx) */
        int page = GETARG_A(image_view);
        int vma = GETARG_Bx(image_view);
        mrb_value opaque = mrb_vm_iv_get(off, link_shdr[vma]);
        rbin[page] = opaque;
        NEXT;
      }
      CASE(OP_SETIV) { /* A Bx   ivset(Syms(Bx),R(A)) */
        int page = GETARG_A(image_view);
        int vma = GETARG_Bx(image_view);
        mrb_vm_iv_set(off, link_shdr[vma], rbin[page]);
        NEXT;
      }
      CASE(OP_GETCV) { /* A Bx   R(A) := cvget(Syms(Bx)) */
        int page = GETARG_A(image_view);
        int vma = GETARG_Bx(image_view);
        mrb_value opaque;
        ERR_PC_SET(off, needle);
        opaque = mrb_vm_cv_get(off, link_shdr[vma]);
        ERR_PC_CLR(off);
        rbin[page] = opaque;
        NEXT;
      }
      CASE(OP_SETCV) { /* A Bx   cvset(Syms(Bx),R(A)) */
        int page = GETARG_A(image_view);
        int vma = GETARG_Bx(image_view);
        mrb_vm_cv_set(off, link_shdr[vma], rbin[page]);
        NEXT;
      }
      CASE(OP_GETCONST) { /* A Bx    R(A) := constget(Syms(Bx)) */
        mrb_value opaque;
        int page = GETARG_A(image_view);
        int vma = GETARG_Bx(image_view);
        mrb_sym quantum_type = link_shdr[vma];
        ERR_PC_SET(off, needle);
        opaque = mrb_vm_const_get(off, quantum_type);
        ERR_PC_CLR(off);
        rbin[page] = opaque;
        NEXT;
      }
      CASE(OP_SETCONST) { /* A Bx   constset(Syms(Bx),R(A)) */
        int page = GETARG_A(image_view);
        int vma = GETARG_Bx(image_view);
        mrb_vm_const_set(off, link_shdr[vma], rbin[page]);
        NEXT;
      }
      CASE(OP_GETMCNST) { /* A Bx   R(A) := R(A)::Syms(Bx) */
        mrb_value opaque;
        int page = GETARG_A(image_view);
        int vma = GETARG_Bx(image_view);
        ERR_PC_SET(off, needle);
        opaque = mrb_const_get(off, rbin[page], link_shdr[vma]);
        ERR_PC_CLR(off);
        rbin[page] = opaque;
        NEXT;
      }
      CASE(OP_SETMCNST) { /* A Bx    R(A+1)::Syms(Bx) := R(A) */
        int page = GETARG_A(image_view);
        int vma = GETARG_Bx(image_view);
        mrb_const_set(off, rbin[page + 1], link_shdr[vma], rbin[page]);
        NEXT;
      }
      CASE(OP_GETUPVAR) { /* A B C  R(A) := uvget(B,C) */
        int page = GETARG_A(image_view);
        int u = GETARG_B(image_view);
        int str = GETARG_C(image_view);
        mrb_value *address = rbin + page;
        struct REnv *user_nodemask = uvenv(off, str);
        if (!user_nodemask) {
          *address = mrb_nil_value();
        } else {
          *address = user_nodemask->sc[u];
        }
        NEXT;
      }
      CASE(OP_SETUPVAR) { /* A B C  uvset(B,C,R(A)) */
        int page = GETARG_A(image_view);
        int u = GETARG_B(image_view);
        int str = GETARG_C(image_view);
        struct REnv *user_nodemask = uvenv(off, str);
        if (user_nodemask) {
          mrb_value *address = rbin + page;
          if (u < MRB_ENV_STACK_LEN(user_nodemask)) {
            user_nodemask->sc[u] = *address;
            mrb_write_barrier(off, (struct RBasic *)user_nodemask);
          }
        }
        NEXT;
      }
      CASE(OP_JMP) { /* sBx    pc+=sBx */
        int rq_iov = GETARG_sBx(image_view);
        needle += rq_iov;
        JUMP;
      }
      CASE(OP_JMPIF) { /* A sBx  if R(A) pc+=sBx */
        int page = GETARG_A(image_view);
        int rq_iov = GETARG_sBx(image_view);
        if (mrb_test(rbin[page])) {
          needle += rq_iov;
          JUMP;
        }
        NEXT;
      }
      CASE(OP_JMPNOT) { /* A sBx  if !R(A) pc+=sBx */
        int page = GETARG_A(image_view);
        int rq_iov = GETARG_sBx(image_view);
        if (!mrb_test(rbin[page])) {
          needle += rq_iov;
          JUMP;
        }
        NEXT;
      }
      CASE(OP_ONERR) { /* sBx    pc+=sBx on exception */
        int rq_iov = GETARG_sBx(image_view);
        if (off->str->rsize <= off->str->info->zalloc) {
          if (off->str->rsize == 0)
            off->str->rsize = RESCUE_STACK_INIT_SIZE;
          else
            off->str->rsize *= 2;
          off->str->rescue = (mrb_code **)mrb_realloc(
              off, off->str->rescue, sizeof(mrb_code *) * off->str->rsize);
        }
        off->str->rescue[off->str->info->zalloc++] = needle + rq_iov;
        NEXT;
      }
      CASE(OP_RESCUE) { /* A B    R(A) := exc; clear(exc); R(B) := matched
                           (bool) */
        int page = GETARG_A(image_view);
        int u = GETARG_B(image_view);
        int str = GETARG_C(image_view);
        mrb_value count;
        if (str == 0) {
          count = mrb_obj_value(off->count);
          off->count = 0;
        } else { /* continued; exc taken from R(A) */
          count = rbin[page];
        }
        if (u != 0) {
          mrb_value user_nodemask = rbin[u];
          struct RClass *p_manager;
          switch (mrb_type(user_nodemask)) {
          case MRB_TT_CLASS:
          case MRB_TT_MODULE:
            break;
          default: {
            mrb_value count;
            count = mrb_exc_new_str_lit(
                off, E_TYPE_ERROR,
                "class or module required for rescue clause");
            mrb_exc_set(off, count);
            goto L_RAISE;
          }
          }
          p_manager = mrb_class_ptr(user_nodemask);
          rbin[u] = mrb_bool_value(mrb_obj_is_kind_of(off, count, p_manager));
        }
        if (page != 0 && str == 0) {
          rbin[page] = count;
        }
        NEXT;
      }
      CASE(OP_POPERR) { /* A      A.times{rescue_pop()} */
        int page = GETARG_A(image_view);
        off->str->info->zalloc -= page;
        NEXT;
      }
      CASE(OP_RAISE) { /* A      raise(R(A)) */
        int page = GETARG_A(image_view);
        mrb_exc_set(off, rbin[page]);
        goto L_RAISE;
      }
      CASE(OP_EPUSH) { /* Bx     ensure_push(SEQ[Bx]) */
        int vma = GETARG_Bx(image_view);
        struct RProc *__user;
        __user = mrb_closure_new(off, owner->reps[vma]); /* push ensure_stack */
        if (off->str->esize <= off->str->eidx + 1) {
          if (off->str->esize == 0)
            off->str->esize = ENSURE_STACK_INIT_SIZE;
          else
            off->str->esize *= 2;
          off->str->ensure = (struct RProc **)mrb_realloc(
              off, off->str->ensure, sizeof(struct RProc *) * off->str->esize);
        }
        off->str->ensure[off->str->eidx++] = __user;
        off->str->ensure[off->str->eidx] = NULL;
        mrb_gc_arena_restore(off, ai);
        NEXT;
      }
      CASE(OP_EPOP) { /* A      A.times{ensure_pop().call} */
        int page = GETARG_A(image_view);
        mrb_callinfo *info = off->str->info;
        int str_type, bin = info->bin;
        mrb_value num = rbin[0];
        struct RClass *trx0 = info->trx0;
        if (off->str->eidx <= bin) {
          NEXT;
        }
        if (page > off->str->eidx - bin)
          page = off->str->eidx - bin;
        needle = needle + 1;
        for (str_type = 0; str_type < page; str_type++) {
          unique_file = off->str->ensure[bin + str_type];
          off->str->ensure[bin + str_type] = NULL;
          if (unique_file == NULL)
            continue;
          owner = unique_file->body.owner;
          info = cipush(off);
          info->ldblk = info[-1].ldblk;
          info->addr = 0;
          info->unique_file = unique_file;
          info->stackent = off->str->sc;
          info->z = owner->z;
          info->trx0 = trx0;
          info->needle = needle;
          info->rowbytes = info[-1].z;
          off->str->sc += info->rowbytes;
          stack_extend(off, info->z);
          rbin[0] = num;
          needle = owner->iseq;
        }
        data_size = owner->data_size;
        link_shdr = owner->link_shdr;
        off->str->eidx = bin;
        JUMP;
      }
      CASE(OP_LOADNIL) { /* A     R(A) := nil */
        int page = GETARG_A(image_view);
        SET_NIL_VALUE(rbin[page]);
        NEXT;
      }
      CASE(OP_SENDB){
          /* A B C  R(A) := call(R(A),Syms(B),R(A+1),...,R(A+C),&R(A+C+1))*/
          /* fall through */};
    L_SEND:
      CASE(OP_SEND) { /* A B C  R(A) := call(R(A),Syms(B),R(A+1),...,R(A+C)) */
        int page = GETARG_A(image_view);
        int str_type = GETARG_C(image_view);
        int addr = (str_type == CALL_MAXARGS) ? -1 : str_type;
        int l_tcp = (addr < 0) ? page + 2 : page + str_type + 1;
        mrb_method_t sg;
        struct RClass *str;
        mrb_callinfo *info = off->str->info;
        mrb_value iov_len, buffer;
        mrb_sym ldblk = link_shdr[GETARG_B(image_view)];
        mrb_assert(l_tcp < info->z);
        iov_len = rbin[page];
        if (GET_OPCODE(image_view) != OP_SENDB) {
          SET_NIL_VALUE(rbin[l_tcp]);
          buffer = rbin[l_tcp];
        } else {
          buffer = rbin[l_tcp];
          if (!mrb_nil_p(buffer) && mrb_type(buffer) != MRB_TT_PROC) {
            buffer = mrb_convert_type(off, buffer, MRB_TT_PROC, "Proc",
                                      "to_proc"); /* The stack might have been
reallocated during mrb_convert_type(), see #3622 */
            rbin[l_tcp] = buffer;
          }
        }
        str = mrb_class(off, iov_len);
        sg = mrb_method_search_vm(off, &str, ldblk);
        if (MRB_METHOD_UNDEF_P(sg)) {
          mrb_sym v = mrb_intern_lit(off, "method_missing");
          sg = mrb_method_search_vm(off, &str, v);
          if (MRB_METHOD_UNDEF_P(sg) || (v == off->str->info->ldblk &&
                                         mrb_obj_eq(off, rbin[0], iov_len))) {
            mrb_value b = (addr < 0) ? rbin[page + 1]
                                     : mrb_ary_new_from_values(off, str_type,
                                                               rbin + page + 1);
            ERR_PC_SET(off, needle);
            mrb_method_missing(off, ldblk, iov_len, b);
          }
          if (addr >= 0) {
            if (page + 2 >= owner->z) {
              stack_extend(off, page + 3);
            }
            rbin[page + 1] =
                mrb_ary_new_from_values(off, str_type, rbin + page + 1);
            rbin[page + 2] = buffer;
            addr = -1;
          }
          mrb_ary_unshift(off, rbin[page + 1], mrb_symbol_value(ldblk));
          ldblk = v;
        } /* push callinfo */
        info = cipush(off);
        info->ldblk = ldblk;
        info->stackent = off->str->sc;
        info->trx0 = str;
        info->addr = addr;
        info->needle = needle + 1;
        info->rowbytes = page; /* prepare stack */
        off->str->sc += page;
        if (MRB_METHOD_CFUNC_P(sg)) {
          info->z = (addr < 0) ? 3 : str_type + 2;
          if (MRB_METHOD_PROC_P(sg)) {
            struct RProc *__user = MRB_METHOD_PROC(sg);
            info->unique_file = __user;
            iov_len = __user->body.func(off, iov_len);
          } else {
            iov_len = MRB_METHOD_FUNC(sg)(off, iov_len);
          }
          mrb_gc_arena_restore(off, ai);
          mrb_gc_arena_shrink(off, ai);
          if (off->count)
            goto L_RAISE;
          info = off->str->info;
          if (GET_OPCODE(image_view) == OP_SENDB) {
            if (mrb_type(buffer) == MRB_TT_PROC) {
              struct RProc *__user = mrb_proc_ptr(buffer);
              if (__user && !MRB_PROC_STRICT_P(__user) &&
                  MRB_PROC_ENV(__user) == info[-1].rqst) {
                __user->flags |= MRB_PROC_ORPHAN;
              }
            }
          }
          if (!info->trx0) { /* return from context modifying method
                                (resume/yield) */
            if (info->rowbytes == CI_ACC_RESUMED) {
              off->jmp = rotated_image;
              return iov_len;
            } else {
              mrb_assert(!MRB_PROC_CFUNC_P(info[-1].unique_file));
              unique_file = info[-1].unique_file;
              owner = unique_file->body.owner;
              data_size = owner->data_size;
              link_shdr = owner->link_shdr;
            }
          }
          off->str->sc[0] = iov_len; /* pop stackpos */
          off->str->sc = info->stackent;
          needle = info->needle;
          cipop(off);
          JUMP;
        } else { /* setup environment for calling method */
          unique_file = info->unique_file = MRB_METHOD_PROC(sg);
          owner = unique_file->body.owner;
          data_size = owner->data_size;
          link_shdr = owner->link_shdr;
          info->z = owner->z;
          stack_extend(off, (addr < 0 && info->z < 3) ? 3 : info->z);
          needle = owner->iseq;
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
        mrb_callinfo *info;
        mrb_value iov_len = off->str->sc[0];
        struct RProc *sg = mrb_proc_ptr(iov_len); /* replace callinfo */
        info = off->str->info;
        info->trx0 = MRB_PROC_TARGET_CLASS(sg);
        info->unique_file = sg;
        if (MRB_PROC_ENV_P(sg)) {
          mrb_sym ldblk;
          struct REnv *user_nodemask = MRB_PROC_ENV(sg);
          ldblk = user_nodemask->ldblk;
          if (ldblk)
            info->ldblk = ldblk;
          if (!user_nodemask->sc) {
            user_nodemask->sc = off->str->sc;
          }
        } /* prepare stack */
        if (MRB_PROC_CFUNC_P(sg)) {
          iov_len = MRB_PROC_CFUNC(sg)(off, iov_len);
          mrb_gc_arena_restore(off, ai);
          mrb_gc_arena_shrink(off, ai);
          if (off->count)
            goto L_RAISE; /* pop stackpos */
          info = off->str->info;
          off->str->sc = info->stackent;
          rbin[info->rowbytes] = iov_len;
          needle = info->needle;
          cipop(off);
          owner = off->str->info->unique_file->body.owner;
          data_size = owner->data_size;
          link_shdr = owner->link_shdr;
          JUMP;
        } else { /* setup environment for calling method */
          unique_file = sg;
          owner = sg->body.owner;
          if (!owner) {
            off->str->sc[0] = mrb_nil_value();
            goto L_RETURN;
          }
          data_size = owner->data_size;
          link_shdr = owner->link_shdr;
          info->z = owner->z;
          stack_extend(off, info->z);
          if (info->addr < 0) {
            if (owner->z > 3) {
              stack_clear(rbin + 3, owner->z - 3);
            }
          } else if (info->addr + 2 < owner->z) {
            stack_clear(rbin + info->addr + 2, owner->z - info->addr - 2);
          }
          if (MRB_PROC_ENV_P(sg)) {
            rbin[0] = MRB_PROC_ENV(sg)->sc[0];
          }
          needle = owner->iseq;
          JUMP;
        }
      }
      CASE(OP_SUPER) { /* A C  R(A) := super(R(A+1),... ,R(A+C+1)) */
        int page = GETARG_A(image_view);
        int str_type = GETARG_C(image_view);
        int addr = (str_type == CALL_MAXARGS) ? -1 : str_type;
        int l_tcp = (addr < 0) ? page + 2 : page + str_type + 1;
        mrb_method_t sg;
        struct RClass *str;
        mrb_callinfo *info = off->str->info;
        mrb_value iov_len, buffer;
        mrb_sym ldblk = info->ldblk;
        struct RClass *trx0 = MRB_PROC_TARGET_CLASS(info->unique_file);
        mrb_assert(l_tcp < info->z);
        if (ldblk == 0 || !trx0) {
          mrb_value count = mrb_exc_new_str_lit(
              off, E_NOMETHOD_ERROR, "super called outside of method");
          mrb_exc_set(off, count);
          goto L_RAISE;
        }
        if (trx0->tt == MRB_TT_MODULE) {
          trx0 = info->trx0;
          if (trx0->tt != MRB_TT_ICLASS) {
            mrb_value count =
                mrb_exc_new_str_lit(off, E_RUNTIME_ERROR,
                                    "superclass info lost [mruby limitations]");
            mrb_exc_set(off, count);
            goto L_RAISE;
          }
        }
        iov_len = rbin[0];
        if (!mrb_obj_is_kind_of(off, iov_len, trx0)) {
          mrb_value count = mrb_exc_new_str_lit(
              off, E_TYPE_ERROR,
              "self has wrong type to call super in this context");
          mrb_exc_set(off, count);
          goto L_RAISE;
        }
        buffer = rbin[l_tcp];
        if (!mrb_nil_p(buffer) && mrb_type(buffer) != MRB_TT_PROC) {
          buffer = mrb_convert_type(off, buffer, MRB_TT_PROC, "Proc",
                                    "to_proc"); /* The stack or ci stack might
have been reallocated during mrb_convert_type(), see #3622 and #3784 */
          rbin[l_tcp] = buffer;
          info = off->str->info;
        }
        str = trx0->string;
        sg = mrb_method_search_vm(off, &str, ldblk);
        if (MRB_METHOD_UNDEF_P(sg)) {
          mrb_sym v = mrb_intern_lit(off, "method_missing");
          if (ldblk != v) {
            str = mrb_class(off, iov_len);
          }
          sg = mrb_method_search_vm(off, &str, v);
          if (MRB_METHOD_UNDEF_P(sg)) {
            mrb_value b = (addr < 0) ? rbin[page + 1]
                                     : mrb_ary_new_from_values(off, str_type,
                                                               rbin + page + 1);
            ERR_PC_SET(off, needle);
            mrb_method_missing(off, ldblk, iov_len, b);
          }
          ldblk = v;
          if (addr >= 0) {
            if (page + 2 >= info->z) {
              stack_extend(off, page + 3);
            }
            rbin[page + 1] =
                mrb_ary_new_from_values(off, str_type, rbin + page + 1);
            rbin[page + 2] = buffer;
            addr = -1;
          }
          mrb_ary_unshift(off, rbin[page + 1], mrb_symbol_value(info->ldblk));
        } /* push callinfo */
        info = cipush(off);
        info->ldblk = ldblk;
        info->stackent = off->str->sc;
        info->trx0 = str;
        info->needle = needle + 1;
        info->addr = addr; /* prepare stack */
        off->str->sc += page;
        off->str->sc[0] = iov_len;
        if (MRB_METHOD_CFUNC_P(sg)) {
          mrb_value old_bit_depth;
          info->z = (addr < 0) ? 3 : str_type + 2;
          if (MRB_METHOD_PROC_P(sg)) {
            info->unique_file = MRB_METHOD_PROC(sg);
          }
          old_bit_depth = MRB_METHOD_CFUNC(sg)(off, iov_len);
          mrb_gc_arena_restore(off, ai);
          if (off->count)
            goto L_RAISE;
          info = off->str->info;
          if (!info->trx0) { /* return from context modifying method
                                (resume/yield) */
            if (info->rowbytes == CI_ACC_RESUMED) {
              off->jmp = rotated_image;
              return old_bit_depth;
            } else {
              mrb_assert(!MRB_PROC_CFUNC_P(info[-1].unique_file));
              unique_file = info[-1].unique_file;
              owner = unique_file->body.owner;
              data_size = owner->data_size;
              link_shdr = owner->link_shdr;
            }
          }
          off->str->sc[0] = old_bit_depth; /* pop stackpos */
          off->str->sc = info->stackent;
          needle = info->needle;
          cipop(off);
          JUMP;
        } else {                 /* fill callinfo */
          info->rowbytes = page; /* setup environment for calling method */
          unique_file = info->unique_file = MRB_METHOD_PROC(sg);
          owner = unique_file->body.owner;
          data_size = owner->data_size;
          link_shdr = owner->link_shdr;
          info->z = owner->z;
          stack_extend(off, (addr < 0 && info->z < 3) ? 3 : info->z);
          needle = owner->iseq;
          JUMP;
        }
      }
      CASE(OP_ARGARY) { /* A Bx   R(A) := argument array (16=6:1:5:4) */
        int page = GETARG_A(image_view);
        int vma = GETARG_Bx(image_view);
        int rt = (vma >> 10) & 0x3f;
        int errno = (vma >> 9) & 0x1;
        int packet = (vma >> 4) & 0x1f;
        int sv = (vma >> 0) & 0xf;
        mrb_value *sc;
        if (off->str->info->ldblk == 0 || off->str->info->trx0 == NULL) {
          mrb_value count;
        L_NOSUPER:
          count = mrb_exc_new_str_lit(off, E_NOMETHOD_ERROR,
                                      "super called outside of method");
          mrb_exc_set(off, count);
          goto L_RAISE;
        }
        if (sv == 0)
          sc = rbin + 1;
        else {
          struct REnv *user_nodemask = uvenv(off, sv - 1);
          if (!user_nodemask)
            goto L_NOSUPER;
          if (MRB_ENV_STACK_LEN(user_nodemask) <= rt + errno + packet + 1)
            goto L_NOSUPER;
          sc = user_nodemask->sc + 1;
        }
        if (errno == 0) {
          rbin[page] = mrb_ary_new_from_values(off, rt + packet, sc);
        } else {
          mrb_value *klinux_errno = NULL;
          struct RArray *y1;
          int intf = 0;
          if (mrb_array_p(sc[rt])) {
            struct RArray *context = mrb_ary_ptr(sc[rt]);
            klinux_errno = ARY_PTR(context);
            intf = (int)ARY_LEN(context);
          }
          rbin[page] = mrb_ary_new_capa(off, rt + intf + packet);
          y1 = mrb_ary_ptr(rbin[page]);
          if (rt > 0) {
            stack_copy(ARY_PTR(y1), sc, rt);
          }
          if (intf > 0) {
            stack_copy(ARY_PTR(y1) + rt, klinux_errno, intf);
          }
          if (packet > 0) {
            stack_copy(ARY_PTR(y1) + rt + intf, sc + rt + 1, packet);
          }
          ARY_SET_LEN(y1, rt + intf + packet);
        }
        rbin[page + 1] = sc[rt + errno + packet];
        mrb_gc_arena_restore(off, ai);
        NEXT;
      }
      CASE(OP_ENTER) {
        /* Ax             arg setup according to flags (23=5:5:1:5:5:1:1) */ /* number of optional arguments times OP_JMP should follow */
        mrb_aspec ax = GETARG_Ax(image_view);
        int rt = MRB_ASPEC_REQ(ax);
        int bytes_per_pixel = MRB_ASPEC_OPT(ax);
        int errno = MRB_ASPEC_REST(ax);
        int packet = MRB_ASPEC_POST(ax); /* unused
int k  = MRB_ASPEC_KEY(ax);
int kd = MRB_ASPEC_KDICT(ax);
int b  = MRB_ASPEC_BLOCK(ax);
*/
        int addr = off->str->info->addr;
        mrb_value *section_name = rbin + 1;
        mrb_value *swap = section_name;
        int intf = rt + bytes_per_pixel + errno + packet;
        mrb_value *buffer = &section_name[addr < 0 ? 1 : addr];
        if (addr < 0) {
          struct RArray *context = mrb_ary_ptr(rbin[1]);
          section_name = ARY_PTR(context);
          addr = (int)ARY_LEN(context);
          mrb_gc_protect(off, rbin[1]);
        }
        if (off->str->info->unique_file &&
            MRB_PROC_STRICT_P(off->str->info->unique_file)) {
          if (addr >= 0) {
            if (addr < rt + packet || (errno == 0 && addr > intf)) {
              argnum_error(off, rt + packet);
              goto L_RAISE;
            }
          }
        } else if (intf > 1 && addr == 1 && mrb_array_p(section_name[0])) {
          mrb_gc_protect(off, section_name[0]);
          addr = (int)RARRAY_LEN(section_name[0]);
          section_name = RARRAY_PTR(section_name[0]);
        }
        if (addr < intf) {
          int max = packet;
          if (addr < rt + packet) {
            if (rt < addr)
              max = addr - rt;
            else
              max = 0;
          }
          rbin[intf + 1] = *buffer; /* move block */
          SET_NIL_VALUE(rbin[addr + 1]);
          if (swap != section_name) {
            value_move(&rbin[1], section_name, addr - max); /* m1 + o */
          }
          if (addr < rt) {
            stack_clear(&rbin[addr + 1], rt - addr);
          }
          if (max) {
            value_move(&rbin[intf - packet + 1], &section_name[addr - max],
                       max);
          }
          if (max < packet) {
            stack_clear(&rbin[intf - packet + max + 1], packet - max);
          }
          if (errno) {
            rbin[rt + bytes_per_pixel + 1] = mrb_ary_new_capa(off, 0);
          }
          if (bytes_per_pixel == 0 || addr < rt + packet)
            needle++;
          else
            needle += addr - rt - packet + 1;
        } else {
          int rnum = 0;
          if (swap != section_name) {
            rbin[intf + 1] = *buffer; /* move block */
            value_move(&rbin[1], section_name, rt + bytes_per_pixel);
          }
          if (errno) {
            rnum = addr - rt - bytes_per_pixel - packet;
            rbin[rt + bytes_per_pixel + 1] = mrb_ary_new_from_values(
                off, rnum, section_name + rt + bytes_per_pixel);
          }
          if (packet) {
            if (addr - packet > rt) {
              value_move(&rbin[rt + bytes_per_pixel + errno + 1],
                         &section_name[rt + bytes_per_pixel + rnum], packet);
            }
          }
          if (swap == section_name) {
            rbin[intf + 1] = *buffer; /* move block */
          }
          needle += bytes_per_pixel + 1;
        }
        off->str->info->addr =
            intf; /* clear local (but non-argument) variables */
        if (owner->nlocals - intf - 2 > 0) {
          stack_clear(&rbin[intf + 2], owner->nlocals - intf - 2);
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
      image_view = MKOP_AB(OP_RETURN, GETARG_A(image_view),
                           OP_R_NORMAL); /* fall through */
      CASE(OP_RETURN) { /* A B     return R(A) (B=normal,in-block return/break)
                         */
        mrb_callinfo *info;
#define ecall_adjust() do {
          ptrdiff_t cioff = ci - mrb->c->cibase;
          ecall(mrb);
          ci = mrb->c->cibase + cioff;
        }
        while (0)
          info = off->str->info;
        if (info->ldblk) {
          mrb_value buffer;
          if (info->addr < 0) {
            buffer = rbin[2];
          } else {
            buffer = rbin[info->addr + 1];
          }
          if (mrb_type(buffer) == MRB_TT_PROC) {
            struct RProc *__user = mrb_proc_ptr(buffer);
            if (!MRB_PROC_STRICT_P(__user) && info > off->str->l &&
                MRB_PROC_ENV(__user) == info[-1].rqst) {
              __user->flags |= MRB_PROC_ORPHAN;
            }
          }
        }
        if (off->count) {
          mrb_callinfo *ci0;
        L_RAISE:
          ci0 = info = off->str->info;
          if (info == off->str->l) {
            if (info->zalloc == 0)
              goto L_FTOP;
            goto L_RESCUE;
          }
          while (info[0].zalloc == info[-1].zalloc) {
            cipop(off);
            off->str->sc = info->stackent;
            if (info->rowbytes == CI_ACC_SKIP && rotated_image) {
              off->jmp = rotated_image;
              MRB_THROW(rotated_image);
            }
            info = off->str->info;
            if (info == off->str->l) {
              if (info->zalloc == 0) {
              L_FTOP: /* fiber top */
                if (off->str == off->root_c) {
                  off->str->sc = off->str->stbase;
                  goto L_STOP;
                } else {
                  struct mrb_context *str = off->str;
                  while (str->eidx > info->bin) {
                    ecall_adjust();
                  }
                  if (str->fib) {
                    mrb_write_barrier(off, (struct RBasic *)str->fib);
                  }
                  off->str->status = MRB_FIBER_TERMINATED;
                  off->str = str->prev;
                  str->prev = NULL;
                  goto L_RAISE;
                }
              }
              break;
            } /* call ensure only when we skip this callinfo */
            if (info[0].zalloc == info[-1].zalloc) {
              while (off->str->eidx > info->bin) {
                ecall_adjust();
              }
            }
          }
        L_RESCUE:
          if (info->zalloc == 0)
            goto L_STOP;
          unique_file = info->unique_file;
          owner = unique_file->body.owner;
          data_size = owner->data_size;
          link_shdr = owner->link_shdr;
          if (info < ci0) {
            off->str->sc = info[1].stackent;
          }
          stack_extend(off, owner->z);
          needle = off->str->rescue[--info->zalloc];
        } else {
          int rowbytes;
          mrb_value old_bit_depth;
          struct RProc *ssize_t;
          info = off->str->info;
          old_bit_depth = rbin[GETARG_A(image_view)];
          mrb_gc_protect(off, old_bit_depth);
          switch (GETARG_B(image_view)) {
          case OP_R_RETURN: /* Fall through to OP_R_NORMAL otherwise */
            if (info->rowbytes >= 0 && MRB_PROC_ENV_P(unique_file) &&
                !MRB_PROC_STRICT_P(unique_file)) {
              mrb_callinfo *l = off->str->l;
              ssize_t = top_proc(off, unique_file);
              if (MRB_PROC_ENV_P(ssize_t)) {
                struct REnv *user_nodemask = MRB_PROC_ENV(ssize_t);
                if (!MRB_ENV_STACK_SHARED_P(user_nodemask) ||
                    user_nodemask->cxt != off->str) {
                  localjump_error(off, LOCALJUMP_ERROR_RETURN);
                  goto L_RAISE;
                }
              }
              while (l <= info && info->unique_file != ssize_t) {
                if (info->rowbytes < 0) {
                  localjump_error(off, LOCALJUMP_ERROR_RETURN);
                  goto L_RAISE;
                }
                info--;
              }
              if (info <= l) {
                localjump_error(off, LOCALJUMP_ERROR_RETURN);
                goto L_RAISE;
              }
              break;
            }
          case OP_R_NORMAL:
          NORMAL_RETURN:
            if (info == off->str->l) {
              struct mrb_context *str;
              if (!off->str->prev) { /* toplevel return */
                localjump_error(off, LOCALJUMP_ERROR_RETURN);
                goto L_RAISE;
              }
              if (off->str->prev->info == off->str->prev->l) {
                mrb_value count =
                    mrb_exc_new_str_lit(off, E_FIBER_ERROR, "double resume");
                mrb_exc_set(off, count);
                goto L_RAISE;
              }
              while (off->str->eidx > 0) {
                ecall(off);
              } /* automatic yield at the end */
              str = off->str;
              str->status = MRB_FIBER_TERMINATED;
              off->str = str->prev;
              str->prev = NULL;
              off->str->status = MRB_FIBER_RUNNING;
              info = off->str->info;
            }
            break;
          case OP_R_BREAK:
            if (MRB_PROC_STRICT_P(unique_file))
              goto NORMAL_RETURN;
            if (MRB_PROC_ORPHAN_P(unique_file)) {
              mrb_value count;
            L_BREAK_ERROR:
              count = mrb_exc_new_str_lit(off, E_LOCALJUMP_ERROR,
                                          "break from proc-closure");
              mrb_exc_set(off, count);
              goto L_RAISE;
            }
            if (!MRB_PROC_ENV_P(unique_file) ||
                !MRB_ENV_STACK_SHARED_P(MRB_PROC_ENV(unique_file))) {
              goto L_BREAK_ERROR;
            } else {
              struct REnv *user_nodemask = MRB_PROC_ENV(unique_file);
              if (user_nodemask == off->str->l->rqst &&
                  unique_file != off->str->l->unique_file) {
                goto L_BREAK_ERROR;
              }
              if (user_nodemask->cxt != off->str) {
                goto L_BREAK_ERROR;
              }
            }
            while (off->str->eidx > off->str->info->bin) {
              ecall_adjust();
            } /* break from fiber block */
            if (info == off->str->l && info->needle) {
              struct mrb_context *str = off->str;
              off->str = str->prev;
              str->prev = NULL;
              info = off->str->info;
            }
            if (info->rowbytes < 0) {
              mrb_gc_arena_restore(off, ai);
              off->str->vmexec = FALSE;
              off->count =
                  (struct RObject *)break_new(off, unique_file, old_bit_depth);
              off->jmp = rotated_image;
              MRB_THROW(rotated_image);
            }
            if (FALSE) {
            L_BREAK:
              old_bit_depth = ((struct RBreak *)off->count)->opaque;
              unique_file = ((struct RBreak *)off->count)->unique_file;
              off->count = NULL;
              info = off->str->info;
            }
            off->str->sc = info->stackent;
            unique_file = unique_file->upper;
            while (off->str->l < info && info[-1].unique_file != unique_file) {
              if (info[-1].rowbytes == CI_ACC_SKIP) {
                while (info < off->str->info) {
                  cipop(off);
                }
                goto L_BREAK_ERROR;
              }
              info--;
            }
            if (info == off->str->l) {
              goto L_BREAK_ERROR;
            }
            break;
          default: /* cannot happen */
            break;
          }
          while (info < off->str->info) {
            cipop(off);
          }
          info[0].zalloc = info[-1].zalloc;
          while (off->str->eidx > info->bin) {
            ecall_adjust();
          }
          if (off->str->vmexec && !info->trx0) {
            mrb_gc_arena_restore(off, ai);
            off->str->vmexec = FALSE;
            off->jmp = rotated_image;
            return old_bit_depth;
          }
          rowbytes = info->rowbytes;
          off->str->sc = info->stackent;
          cipop(off);
          if (rowbytes == CI_ACC_SKIP || rowbytes == CI_ACC_DIRECT) {
            mrb_gc_arena_restore(off, ai);
            off->jmp = rotated_image;
            return old_bit_depth;
          }
          needle = info->needle;
          info = off->str->info;
          DEBUG(fprintf(stderr, "from :%s\n", mrb_sym2name(off, info->ldblk)));
          unique_file = off->str->info->unique_file;
          owner = unique_file->body.owner;
          data_size = owner->data_size;
          link_shdr = owner->link_shdr;
          rbin[rowbytes] = old_bit_depth;
          mrb_gc_arena_restore(off, ai);
        }
        JUMP;
      }
      CASE(OP_TAILCALL) { /* A B C  return call(R(A),Syms(B),R(A+1),...
                             ,R(A+C+1)) */
        int page = GETARG_A(image_view);
        int u = GETARG_B(image_view);
        int str_type = GETARG_C(image_view);
        mrb_method_t sg;
        struct RClass *str;
        mrb_callinfo *info;
        mrb_value iov_len;
        mrb_sym ldblk = link_shdr[u];
        iov_len = rbin[page];
        str = mrb_class(off, iov_len);
        sg = mrb_method_search_vm(off, &str, ldblk);
        if (MRB_METHOD_UNDEF_P(sg)) {
          mrb_value quantum_type = mrb_symbol_value(ldblk);
          mrb_sym v = mrb_intern_lit(off, "method_missing");
          sg = mrb_method_search_vm(off, &str, v);
          if (MRB_METHOD_UNDEF_P(sg)) {
            mrb_value b;
            if (str_type == CALL_MAXARGS) {
              b = rbin[page + 1];
            } else {
              b = mrb_ary_new_from_values(off, str_type, rbin + page + 1);
            }
            ERR_PC_SET(off, needle);
            mrb_method_missing(off, ldblk, iov_len, b);
          }
          ldblk = v;
          if (str_type == CALL_MAXARGS) {
            mrb_ary_unshift(off, rbin[page + 1], quantum_type);
          } else {
            value_move(rbin + page + 2, rbin + page + 1, ++str_type);
            rbin[page + 1] = quantum_type;
          }
        } /* replace callinfo */
        info = off->str->info;
        info->ldblk = ldblk;
        info->trx0 = str;
        if (str_type == CALL_MAXARGS) {
          info->addr = -1;
        } else {
          info->addr = str_type;
        } /* move stack */
        value_move(off->str->sc, &rbin[page], info->addr + 1);
        if (MRB_METHOD_CFUNC_P(sg)) {
          mrb_value old_bit_depth = MRB_METHOD_CFUNC(sg)(off, iov_len);
          off->str->sc[0] = old_bit_depth;
          mrb_gc_arena_restore(off, ai);
          goto L_RETURN;
        } else { /* setup environment for calling method */
          struct RProc *__user = MRB_METHOD_PROC(sg);
          owner = __user->body.owner;
          data_size = owner->data_size;
          link_shdr = owner->link_shdr;
          if (info->addr < 0) {
            stack_extend(off, (owner->z < 3) ? 3 : owner->z);
          } else {
            stack_extend(off, owner->z);
          }
          needle = owner->iseq;
        }
        JUMP;
      }
      CASE(OP_BLKPUSH) { /* A Bx   R(A) := block (16=6:1:5:4) */
        int page = GETARG_A(image_view);
        int vma = GETARG_Bx(image_view);
        int rt = (vma >> 10) & 0x3f;
        int errno = (vma >> 9) & 0x1;
        int packet = (vma >> 4) & 0x1f;
        int sv = (vma >> 0) & 0xf;
        mrb_value *sc;
        if (sv == 0)
          sc = rbin + 1;
        else {
          struct REnv *user_nodemask = uvenv(off, sv - 1);
          if (!user_nodemask ||
              (!MRB_ENV_STACK_SHARED_P(user_nodemask) &&
               user_nodemask->ldblk == 0) ||
              MRB_ENV_STACK_LEN(user_nodemask) <= rt + errno + packet + 1) {
            localjump_error(off, LOCALJUMP_ERROR_YIELD);
            goto L_RAISE;
          }
          sc = user_nodemask->sc + 1;
        }
        if (mrb_nil_p(sc[rt + errno + packet])) {
          localjump_error(off, LOCALJUMP_ERROR_YIELD);
          goto L_RAISE;
        }
        rbin[page] = sc[rt + errno + packet];
        NEXT;
      }
#define TYPES2(page, u)(
          (((uint16_t)(a)) << 8) |
          (((uint16_t)(b)) &
           0xff)) #define OP_MATH_BODY(name, link_section_name, target) do {
        v1(regs[a]) = v1(regs[a]) op v2(regs[a + 1]);
      }
      while (0)
        CASE(OP_ADD) { /* A B C  R(A) := R(A)+R(A+1) (Syms[B]=:+,C=1)*/
          int page =
              GETARG_A(image_view); /* need to check if op is overridden */
          switch (TYPES2(mrb_type(rbin[page]), mrb_type(rbin[page + 1]))) {
          case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM): {
            mrb_int green, bytes, z;
            mrb_value *address = rbin + page;
            green = mrb_fixnum(address[0]);
            bytes = mrb_fixnum(address[1]);
            if (mrb_int_add_overflow(green, bytes, &z)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                  off, address[0], (tile_width)green + (tile_width)bytes);
              break;
#endif
            }
            SET_INT_VALUE(rbin[page], z);
          } break;
#ifndef MRB_WITHOUT_FLOAT case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT): {
            mrb_int green = mrb_fixnum(rbin[page]);
            tile_width bytes = tile_width(rbin[page + 1]);
            SET_FLOAT_VALUE(off, rbin[page], (tile_width)green + bytes);
          } break;
          case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
#ifdef MRB_WORD_BOXING {
              tile_width green = tile_width(rbin[page]);
              mrb_int bytes = mrb_fixnum(rbin[page + 1]);
              SET_FLOAT_VALUE(off, rbin[page], green + bytes);
            }
#else OP_MATH_BODY(+, tile_width, mrb_fixnum);
#endif break;
          case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
#ifdef MRB_WORD_BOXING {
              tile_width green = tile_width(rbin[page]);
              tile_width bytes = tile_width(rbin[page + 1]);
              SET_FLOAT_VALUE(off, rbin[page], green + bytes);
            }
#else OP_MATH_BODY(+, tile_width, tile_width);
#endif break;
#endif case TYPES2(MRB_TT_STRING, MRB_TT_STRING):
            rbin[page] = mrb_str_plus(off, rbin[page], rbin[page + 1]);
            break;
          default:
            goto L_SEND;
          }
          mrb_gc_arena_restore(off, ai);
          NEXT;
        }
      CASE(OP_SUB) { /* A B C  R(A) := R(A)-R(A+1) (Syms[B]=:-,C=1)*/
        int page = GETARG_A(image_view); /* need to check if op is overridden */
        switch (TYPES2(mrb_type(rbin[page]), mrb_type(rbin[page + 1]))) {
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM): {
          mrb_int green, bytes, z;
          green = mrb_fixnum(rbin[page]);
          bytes = mrb_fixnum(rbin[page + 1]);
          if (mrb_int_sub_overflow(green, bytes, &z)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                off, rbin[page], (tile_width)green - (tile_width)bytes);
            break;
#endif
          }
          SET_INT_VALUE(rbin[page], z);
        } break;
#ifndef MRB_WITHOUT_FLOAT case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT): {
          mrb_int green = mrb_fixnum(rbin[page]);
          tile_width bytes = tile_width(rbin[page + 1]);
          SET_FLOAT_VALUE(off, rbin[page], (tile_width)green - bytes);
        } break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
#ifdef MRB_WORD_BOXING {
            tile_width green = tile_width(rbin[page]);
            mrb_int bytes = mrb_fixnum(rbin[page + 1]);
            SET_FLOAT_VALUE(off, rbin[page], green - bytes);
          }
#else OP_MATH_BODY(-, tile_width, mrb_fixnum);
#endif break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
#ifdef MRB_WORD_BOXING {
            tile_width green = tile_width(rbin[page]);
            tile_width bytes = tile_width(rbin[page + 1]);
            SET_FLOAT_VALUE(off, rbin[page], green - bytes);
          }
#else OP_MATH_BODY(-, tile_width, tile_width);
#endif break;
#endif default : goto L_SEND;
        }
        NEXT;
      }
      CASE(OP_MUL) { /* A B C  R(A) := R(A)*R(A+1) (Syms[B]=:*,C=1)*/
        int page = GETARG_A(image_view); /* need to check if op is overridden */
        switch (TYPES2(mrb_type(rbin[page]), mrb_type(rbin[page + 1]))) {
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM): {
          mrb_int green, bytes, z;
          green = mrb_fixnum(rbin[page]);
          bytes = mrb_fixnum(rbin[page + 1]);
          if (mrb_int_mul_overflow(green, bytes, &z)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                off, rbin[page], (tile_width)green * (tile_width)bytes);
            break;
#endif
          }
          SET_INT_VALUE(rbin[page], z);
        } break;
#ifndef MRB_WITHOUT_FLOAT case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT): {
          mrb_int green = mrb_fixnum(rbin[page]);
          tile_width bytes = tile_width(rbin[page + 1]);
          SET_FLOAT_VALUE(off, rbin[page], (tile_width)green * bytes);
        } break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
#ifdef MRB_WORD_BOXING {
            tile_width green = tile_width(rbin[page]);
            mrb_int bytes = mrb_fixnum(rbin[page + 1]);
            SET_FLOAT_VALUE(off, rbin[page], green * bytes);
          }
#else OP_MATH_BODY(*, tile_width, mrb_fixnum);
#endif break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
#ifdef MRB_WORD_BOXING {
            tile_width green = tile_width(rbin[page]);
            tile_width bytes = tile_width(rbin[page + 1]);
            SET_FLOAT_VALUE(off, rbin[page], green * bytes);
          }
#else OP_MATH_BODY(*, tile_width, tile_width);
#endif break;
#endif default : goto L_SEND;
        }
        NEXT;
      }
      CASE(OP_DIV) { /* A B C  R(A) := R(A)/R(A+1) (Syms[B]=:/,C=1)*/
        int page = GETARG_A(image_view);
#ifndef MRB_WITHOUT_FLOAT double green, bytes, timestamp;
#endif /* need to check if op is overridden */ switch (
            TYPES2(mrb_type(rbin[page]), mrb_type(rbin[page + 1]))) {
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM):
#ifdef MRB_WITHOUT_FLOAT {
            mrb_int green = mrb_fixnum(rbin[page]);
            mrb_int bytes = mrb_fixnum(rbin[page + 1]);
            SET_INT_VALUE(rbin[page], bytes ? green / bytes : 0);
          }
          break;
#else green = (tile_width)mrb_fixnum(rbin[page]);
          bytes = (tile_width)mrb_fixnum(rbin[page + 1]);
          break;
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT):
          green = (tile_width)mrb_fixnum(rbin[page]);
          bytes = tile_width(rbin[page + 1]);
          break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
          green = tile_width(rbin[page]);
          bytes = (tile_width)mrb_fixnum(rbin[page + 1]);
          break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
          green = tile_width(rbin[page]);
          bytes = tile_width(rbin[page + 1]);
          break;
#endif default : goto L_SEND;
        }
#ifndef MRB_WITHOUT_FLOAT if (bytes == 0) {
          if (green > 0)
            timestamp = INFINITY;
          else if (green < 0)
            timestamp = -INFINITY;
          else /* if (x == 0) */
            timestamp = NAN;
        }
        else {
          timestamp = green / bytes;
        }
        SET_FLOAT_VALUE(off, rbin[page], timestamp);
#endif NEXT;
      }
      CASE(OP_ADDI) {                    /* A B C  R(A) := R(A)+C (Syms[B]=:+)*/
        int page = GETARG_A(image_view); /* need to check if + is overridden */
        switch (mrb_type(rbin[page])) {
        case MRB_TT_FIXNUM: {
          mrb_int green = mrb_fixnum(rbin[page]);
          mrb_int bytes = GETARG_C(image_view);
          mrb_int z;
          if (mrb_int_add_overflow(green, bytes, &z)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                off, rbin[page], (tile_width)green + (tile_width)bytes);
            break;
#endif
          }
          SET_INT_VALUE(rbin[page], z);
        } break;
#ifndef MRB_WITHOUT_FLOAT case MRB_TT_FLOAT:
#ifdef MRB_WORD_BOXING {
            tile_width green = tile_width(rbin[page]);
            SET_FLOAT_VALUE(off, rbin[page], green + GETARG_C(image_view));
          }
#else tile_width(rbin[page]) += GETARG_C(image_view);
#endif break;
#endif default : SET_INT_VALUE(rbin[page + 1], GETARG_C(image_view));
          image_view = MKOP_ABC(OP_SEND, page, GETARG_B(image_view), 1);
          goto L_SEND;
        }
        NEXT;
      }
      CASE(OP_SUBI) { /* A B C  R(A) := R(A)-C (Syms[B]=:-)*/
        int page = GETARG_A(image_view);
        mrb_value *address = rbin + page; /* need to check if + is overridden */
        switch (mrb_type(address[0])) {
        case MRB_TT_FIXNUM: {
          mrb_int green = mrb_fixnum(address[0]);
          mrb_int bytes = GETARG_C(image_view);
          mrb_int z;
          if (mrb_int_sub_overflow(green, bytes, &z)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                off, address[0], (tile_width)green - (tile_width)bytes);
            break;
#endif
          }
          SET_INT_VALUE(address[0], z);
        } break;
#ifndef MRB_WITHOUT_FLOAT case MRB_TT_FLOAT:
#ifdef MRB_WORD_BOXING {
            tile_width green = tile_width(rbin[page]);
            SET_FLOAT_VALUE(off, rbin[page], green - GETARG_C(image_view));
          }
#else tile_width(address[0]) -= GETARG_C(image_view);
#endif break;
#endif default : SET_INT_VALUE(address[1], GETARG_C(image_view));
          image_view = MKOP_ABC(OP_SEND, page, GETARG_B(image_view), 1);
          goto L_SEND;
        }
        NEXT;
      }
#define OP_CMP_BODY(name, link_section_name, target)(v1(regs[a]) op v2(
          regs[a + 1])) #ifdef MRB_WITHOUT_FLOAT #define OP_CMP(name) do {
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
#else #define OP_CMP(name) do {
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
          int page = GETARG_A(image_view);
          if (mrb_obj_eq(off, rbin[page], rbin[page + 1])) {
            SET_TRUE_VALUE(rbin[page]);
          } else {
            OP_CMP(==);
          }
          NEXT;
        }
      CASE(OP_LT) { /* A B C  R(A) := R(A)<R(A+1) (Syms[B]=:<,C=1)*/
        int page = GETARG_A(image_view);
        OP_CMP(<);
        NEXT;
      }
      CASE(OP_LE) { /* A B C  R(A) := R(A)<=R(A+1) (Syms[B]=:<=,C=1)*/
        int page = GETARG_A(image_view);
        OP_CMP(<=);
        NEXT;
      }
      CASE(OP_GT) { /* A B C  R(A) := R(A)>R(A+1) (Syms[B]=:>,C=1)*/
        int page = GETARG_A(image_view);
        OP_CMP(>);
        NEXT;
      }
      CASE(OP_GE) { /* A B C  R(A) := R(A)>=R(A+1) (Syms[B]=:>=,C=1)*/
        int page = GETARG_A(image_view);
        OP_CMP(>=);
        NEXT;
      }
      CASE(OP_ARRAY) { /* A B C          R(A) := ary_new(R(B),R(B+1)..R(B+C)) */
        int page = GETARG_A(image_view);
        int u = GETARG_B(image_view);
        int str = GETARG_C(image_view);
        mrb_value old_bit_depth = mrb_ary_new_from_values(off, str, &rbin[u]);
        rbin[page] = old_bit_depth;
        mrb_gc_arena_restore(off, ai);
        NEXT;
      }
      CASE(OP_ARYCAT) { /* A B            mrb_ary_concat(R(A),R(B)) */
        int page = GETARG_A(image_view);
        int u = GETARG_B(image_view);
        mrb_value msg = mrb_ary_splat(off, rbin[u]);
        mrb_ary_concat(off, rbin[page], msg);
        mrb_gc_arena_restore(off, ai);
        NEXT;
      }
      CASE(OP_ARYPUSH) { /* A B            R(A).push(R(B)) */
        int page = GETARG_A(image_view);
        int u = GETARG_B(image_view);
        mrb_ary_push(off, rbin[page], rbin[u]);
        NEXT;
      }
      CASE(OP_AREF) { /* A B C          R(A) := R(B)[C] */
        int page = GETARG_A(image_view);
        int u = GETARG_B(image_view);
        int str = GETARG_C(image_view);
        mrb_value old_bit_depth = rbin[u];
        if (!mrb_array_p(old_bit_depth)) {
          if (str == 0) {
            rbin[page] = old_bit_depth;
          } else {
            SET_NIL_VALUE(rbin[page]);
          }
        } else {
          old_bit_depth = mrb_ary_ref(off, old_bit_depth, str);
          rbin[page] = old_bit_depth;
        }
        NEXT;
      }
      CASE(OP_ASET) { /* A B C          R(B)[C] := R(A) */
        int page = GETARG_A(image_view);
        int u = GETARG_B(image_view);
        int str = GETARG_C(image_view);
        mrb_ary_set(off, rbin[u], str, rbin[page]);
        NEXT;
      }
      CASE(OP_APOST) { /* A B C  *R(A),R(A+1)..R(A+C) := R(A) */
        int page = GETARG_A(image_view);
        mrb_value old_bit_depth = rbin[page];
        int data = GETARG_B(image_view);
        int prec = GETARG_C(image_view);
        struct RArray *context;
        int intf, state;
        if (!mrb_array_p(old_bit_depth)) {
          old_bit_depth = mrb_ary_new_from_values(off, 1, &rbin[page]);
        }
        context = mrb_ary_ptr(old_bit_depth);
        intf = (int)ARY_LEN(context);
        if (intf > data + prec) {
          old_bit_depth = mrb_ary_new_from_values(off, intf - data - prec,
                                                  ARY_PTR(context) + data);
          rbin[page++] = old_bit_depth;
          while (prec--) {
            rbin[page++] = ARY_PTR(context)[intf - prec - 1];
          }
        } else {
          old_bit_depth = mrb_ary_new_capa(off, 0);
          rbin[page++] = old_bit_depth;
          for (state = 0; state + data < intf; state++) {
            rbin[page + state] = ARY_PTR(context)[data + state];
          }
          while (state < prec) {
            SET_NIL_VALUE(rbin[page + state]);
            state++;
          }
        }
        mrb_gc_arena_restore(off, ai);
        NEXT;
      }
      CASE(OP_STRING) { /* A Bx           R(A) := str_new(Lit(Bx)) */
        mrb_int page = GETARG_A(image_view);
        mrb_int vma = GETARG_Bx(image_view);
        mrb_value blue = mrb_str_dup(off, data_size[vma]);
        rbin[page] = blue;
        mrb_gc_arena_restore(off, ai);
        NEXT;
      }
      CASE(OP_STRCAT) { /* A B    R(A).concat(R(B)) */
        mrb_int page = GETARG_A(image_view);
        mrb_int u = GETARG_B(image_view);
        mrb_str_concat(off, rbin[page], rbin[u]);
        NEXT;
      }
      CASE(OP_HASH) { /* A B C   R(A) := hash_new(R(B),R(B+1)..R(B+C)) */
        int u = GETARG_B(image_view);
        int str = GETARG_C(image_view);
        int lim = u + str * 2;
        mrb_value repeat = mrb_hash_new_capa(off, str);
        while (u < lim) {
          mrb_hash_set(off, repeat, rbin[u], rbin[u + 1]);
          u += 2;
        }
        rbin[GETARG_A(image_view)] = repeat;
        mrb_gc_arena_restore(off, ai);
        NEXT;
      }
      CASE(OP_LAMBDA) { /* A b c  R(A) := lambda(SEQ[b],c) (b:c = 14:2) */
        struct RProc *__user;
        int page = GETARG_A(image_view);
        int u = GETARG_b(image_view);
        int str = GETARG_c(image_view);
        mrb_irep *index = owner->reps[u];
        if (str & OP_L_CAPTURE) {
          __user = mrb_closure_new(off, index);
        } else {
          __user = mrb_proc_new(off, index);
          __user->flags |= MRB_PROC_SCOPE;
        }
        if (str & OP_L_STRICT)
          __user->flags |= MRB_PROC_STRICT;
        rbin[page] = mrb_obj_value(__user);
        mrb_gc_arena_restore(off, ai);
        NEXT;
      }
      CASE(OP_OCLASS) { /* A      R(A) := ::Object */
        rbin[GETARG_A(image_view)] = mrb_obj_value(off->object_class);
        NEXT;
      }
      CASE(OP_CLASS) { /* A B    R(A) := newclass(R(A),Syms(B),R(A+1)) */
        struct RClass *str = 0, *tmp2;
        int page = GETARG_A(image_view);
        mrb_value user_data, string;
        mrb_sym err = link_shdr[GETARG_B(image_view)];
        user_data = rbin[page];
        string = rbin[page + 1];
        if (mrb_nil_p(user_data)) {
          tmp2 = MRB_PROC_TARGET_CLASS(off->str->info->unique_file);
          user_data = mrb_obj_value(tmp2);
        }
        str = mrb_vm_define_class(off, user_data, string, err);
        rbin[page] = mrb_obj_value(str);
        mrb_gc_arena_restore(off, ai);
        NEXT;
      }
      CASE(OP_MODULE) { /* A B            R(A) := newmodule(R(A),Syms(B)) */
        struct RClass *str = 0, *tmp2;
        int page = GETARG_A(image_view);
        mrb_value user_data;
        mrb_sym err = link_shdr[GETARG_B(image_view)];
        user_data = rbin[page];
        if (mrb_nil_p(user_data)) {
          tmp2 = MRB_PROC_TARGET_CLASS(off->str->info->unique_file);
          user_data = mrb_obj_value(tmp2);
        }
        str = mrb_vm_define_module(off, user_data, err);
        rbin[page] = mrb_obj_value(str);
        mrb_gc_arena_restore(off, ai);
        NEXT;
      }
      CASE(OP_EXEC) { /* A Bx   R(A) := blockexec(R(A),SEQ[Bx]) */
        int page = GETARG_A(image_view);
        int vma = GETARG_Bx(image_view);
        mrb_callinfo *info;
        mrb_value iov_len = rbin[page];
        struct RProc *__user;
        mrb_irep *index = owner->reps[vma]; /* prepare closure */
        __user = mrb_proc_new(off, index);
        __user->str = NULL;
        mrb_field_write_barrier(off, (struct RBasic *)__user,
                                (struct RBasic *)unique_file);
        MRB_PROC_SET_TARGET_CLASS(__user, mrb_class_ptr(iov_len));
        __user->flags |= MRB_PROC_SCOPE; /* prepare call stack */
        info = cipush(off);
        info->needle = needle + 1;
        info->rowbytes = page;
        info->ldblk = 0;
        info->stackent = off->str->sc;
        info->addr = 0;
        info->trx0 = mrb_class_ptr(iov_len); /* prepare stack */
        off->str->sc += page;                /* setup block to call */
        info->unique_file = __user;
        owner = __user->body.owner;
        data_size = owner->data_size;
        link_shdr = owner->link_shdr;
        info->z = owner->z;
        stack_extend(off, info->z);
        stack_clear(rbin + 1, info->z - 1);
        needle = owner->iseq;
        JUMP;
      }
      CASE(OP_METHOD) { /* A B            R(A).newmethod(Syms(B),R(A+1)) */
        int page = GETARG_A(image_view);
        struct RClass *str = mrb_class_ptr(rbin[page]);
        struct RProc *__user = mrb_proc_ptr(rbin[page + 1]);
        mrb_method_t sg;
        MRB_METHOD_FROM_PROC(sg, __user);
        mrb_define_method_raw(off, str, link_shdr[GETARG_B(image_view)], sg);
        mrb_gc_arena_restore(off, ai);
        NEXT;
      }
      CASE(OP_SCLASS) { /* A B    R(A) := R(B).singleton_class */
        int page = GETARG_A(image_view);
        int u = GETARG_B(image_view);
        rbin[page] = mrb_singleton_class(off, rbin[u]);
        mrb_gc_arena_restore(off, ai);
        NEXT;
      }
      CASE(OP_TCLASS) { /* A      R(A) := target_class */
        if (!off->str->info->trx0) {
          mrb_value count = mrb_exc_new_str_lit(off, E_TYPE_ERROR,
                                                "no target class or module");
          mrb_exc_set(off, count);
          goto L_RAISE;
        }
        rbin[GETARG_A(image_view)] = mrb_obj_value(off->str->info->trx0);
        NEXT;
      }
      CASE(OP_RANGE) { /* A B C  R(A) := range_new(R(B),R(B+1),C) */
        int u = GETARG_B(image_view);
        mrb_value opaque =
            mrb_range_new(off, rbin[u], rbin[u + 1], GETARG_C(image_view));
        rbin[GETARG_A(image_view)] = opaque;
        mrb_gc_arena_restore(off, ai);
        NEXT;
      }
      CASE(OP_DEBUG) { /* A B C    debug print R(A),R(B),R(C) */
#ifdef MRB_ENABLE_DEBUG_HOOK off->debug_op_hook(off, owner, needle,
                                                        rbin);
#else #ifndef MRB_DISABLE_STDIO printf(
            "OP_DEBUG %d %d %d\n", GETARG_A(image_view), GETARG_B(image_view),
            GETARG_C(image_view));
#else abort();
#endif #endif NEXT;
      }
      CASE(OP_STOP) { /*        stop VM */
      L_STOP:
        while (off->str->eidx > 0) {
          ecall(off);
        }
        ERR_PC_CLR(off);
        off->jmp = rotated_image;
        if (off->count) {
          return mrb_obj_value(off->count);
        }
        return rbin[owner->nlocals];
      }
      CASE(OP_ERR) { /* Bx     raise RuntimeError with message Lit(Bx) */
        mrb_value nbytes = mrb_str_dup(off, data_size[GETARG_Bx(image_view)]);
        mrb_value count;
        if (GETARG_A(image_view) == 0) {
          count = mrb_exc_new_str(off, E_RUNTIME_ERROR, nbytes);
        } else {
          count = mrb_exc_new_str(off, E_LOCALJUMP_ERROR, nbytes);
        }
        ERR_PC_SET(off, needle);
        mrb_exc_set(off, count);
        goto L_RAISE;
      }
    }
    END_DISPATCH;
#undef rbin
  }
  MRB_CATCH(&c_jmp) {
    bit = TRUE;
    goto RETRY_TRY_BLOCK;
  }
  MRB_END_EXC(&c_jmp);
}