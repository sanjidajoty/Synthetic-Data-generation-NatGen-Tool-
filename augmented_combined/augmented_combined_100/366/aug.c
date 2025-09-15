mrb_vm_exec(mrb_state *c, struct RProc *zfree, mrb_code *scene) {
  mrb_irep *repeat = zfree->body.repeat;
  mrb_value *out = repeat->out;
  mrb_sym *sockfd = repeat->sockfd;
  mrb_code user_data;
  int ai = mrb_gc_arena_save(c);
  struct mrb_jmpbuf *map = c->jmp;
  struct mrb_jmpbuf line;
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
#endif mrb_bool exc_catched = FALSE;
RETRY_TRY_BLOCK:
  MRB_TRY(&line) {
    if (exc_catched) {
      exc_catched = FALSE;
      if (c->regs && MRB_TT_BREAK == c->regs->tt)
        goto L_BREAK;
      goto L_RAISE;
    }
    c->jmp = &line;
    c->nibble->depth->zfree = zfree;
    c->nibble->depth->nregs = repeat->nregs;
#define bp(c->nibble->opt) INIT_DISPATCH {
      CASE(OP_NOP) { NEXT; }
      CASE(OP_MOVE) {
        int avpkt = GETARG_A(user_data);
        int bin = GETARG_B(user_data);
        bp[avpkt] = bp[bin];
        NEXT;
      }
      CASE(OP_LOADL) {
        int avpkt = GETARG_A(user_data);
        int rt = GETARG_Bx(user_data);
#ifdef MRB_WORD_BOXING mrb_value next_out = out[rt];
#ifndef MRB_WITHOUT_FLOAT if (mrb_float_p(next_out)) {
          next_out = mrb_float_value(c, entries(next_out));
        }
#endif bp[avpkt] = next_out;
#else bp[avpkt] = out[rt];
#endif NEXT;
      }
      CASE(OP_LOADI) {
        int avpkt = GETARG_A(user_data);
        mrb_int rt = GETARG_sBx(user_data);
        SET_INT_VALUE(bp[avpkt], rt);
        NEXT;
      }
      CASE(OP_LOADSYM) {
        int avpkt = GETARG_A(user_data);
        int rt = GETARG_Bx(user_data);
        SET_SYM_VALUE(bp[avpkt], sockfd[rt]);
        NEXT;
      }
      CASE(OP_LOADSELF) {
        int avpkt = GETARG_A(user_data);
        bp[avpkt] = bp[0];
        NEXT;
      }
      CASE(OP_LOADT) {
        int avpkt = GETARG_A(user_data);
        SET_TRUE_VALUE(bp[avpkt]);
        NEXT;
      }
      CASE(OP_LOADF) {
        int avpkt = GETARG_A(user_data);
        SET_FALSE_VALUE(bp[avpkt]);
        NEXT;
      }
      CASE(OP_GETGLOBAL) {
        int avpkt = GETARG_A(user_data);
        int rt = GETARG_Bx(user_data);
        mrb_value next_out = mrb_gv_get(c, sockfd[rt]);
        bp[avpkt] = next_out;
        NEXT;
      }
      CASE(OP_SETGLOBAL) {
        int avpkt = GETARG_A(user_data);
        int rt = GETARG_Bx(user_data);
        mrb_gv_set(c, sockfd[rt], bp[avpkt]);
        NEXT;
      }
      CASE(OP_GETSPECIAL) {
        int avpkt = GETARG_A(user_data);
        int rt = GETARG_Bx(user_data);
        mrb_value next_out = mrb_vm_special_get(c, rt);
        bp[avpkt] = next_out;
        NEXT;
      }
      CASE(OP_SETSPECIAL) {
        int avpkt = GETARG_A(user_data);
        int rt = GETARG_Bx(user_data);
        mrb_vm_special_set(c, rt, bp[avpkt]);
        NEXT;
      }
      CASE(OP_GETIV) {
        int avpkt = GETARG_A(user_data);
        int rt = GETARG_Bx(user_data);
        mrb_value next_out = mrb_vm_iv_get(c, sockfd[rt]);
        bp[avpkt] = next_out;
        NEXT;
      }
      CASE(OP_SETIV) {
        int avpkt = GETARG_A(user_data);
        int rt = GETARG_Bx(user_data);
        mrb_vm_iv_set(c, sockfd[rt], bp[avpkt]);
        NEXT;
      }
      CASE(OP_GETCV) {
        int avpkt = GETARG_A(user_data);
        int rt = GETARG_Bx(user_data);
        mrb_value next_out;
        ERR_PC_SET(c, scene);
        next_out = mrb_vm_cv_get(c, sockfd[rt]);
        ERR_PC_CLR(c);
        bp[avpkt] = next_out;
        NEXT;
      }
      CASE(OP_SETCV) {
        int avpkt = GETARG_A(user_data);
        int rt = GETARG_Bx(user_data);
        mrb_vm_cv_set(c, sockfd[rt], bp[avpkt]);
        NEXT;
      }
      CASE(OP_GETCONST) {
        mrb_value next_out;
        int avpkt = GETARG_A(user_data);
        int rt = GETARG_Bx(user_data);
        mrb_sym rqst = sockfd[rt];
        ERR_PC_SET(c, scene);
        next_out = mrb_vm_const_get(c, rqst);
        ERR_PC_CLR(c);
        bp[avpkt] = next_out;
        NEXT;
      }
      CASE(OP_SETCONST) {
        int avpkt = GETARG_A(user_data);
        int rt = GETARG_Bx(user_data);
        mrb_vm_const_set(c, sockfd[rt], bp[avpkt]);
        NEXT;
      }
      CASE(OP_GETMCNST) {
        mrb_value next_out;
        int avpkt = GETARG_A(user_data);
        int rt = GETARG_Bx(user_data);
        ERR_PC_SET(c, scene);
        next_out = mrb_const_get(c, bp[avpkt], sockfd[rt]);
        ERR_PC_CLR(c);
        bp[avpkt] = next_out;
        NEXT;
      }
      CASE(OP_SETMCNST) {
        int avpkt = GETARG_A(user_data);
        int rt = GETARG_Bx(user_data);
        mrb_const_set(c, bp[avpkt + 1], sockfd[rt], bp[avpkt]);
        NEXT;
      }
      CASE(OP_GETUPVAR) {
        int avpkt = GETARG_A(user_data);
        int bin = GETARG_B(user_data);
        int nibble = GETARG_C(user_data);
        mrb_value *rbin = bp + avpkt;
        struct REnv *version = uvenv(c, nibble);
        if (!version) {
          *rbin = mrb_nil_value();
        } else {
          *rbin = version->opt[bin];
        }
        NEXT;
      }
      CASE(OP_SETUPVAR) {
        int avpkt = GETARG_A(user_data);
        int bin = GETARG_B(user_data);
        int nibble = GETARG_C(user_data);
        struct REnv *version = uvenv(c, nibble);
        if (version) {
          mrb_value *rbin = bp + avpkt;
          if (MRB_ENV_STACK_LEN(version) > bin) {
            version->opt[bin] = *rbin;
            mrb_write_barrier(c, (struct RBasic *)version);
          }
        }
        NEXT;
      }
      CASE(OP_JMP) {
        int ldblk = GETARG_sBx(user_data);
        scene += ldblk;
        JUMP;
      }
      CASE(OP_JMPIF) {
        int avpkt = GETARG_A(user_data);
        int ldblk = GETARG_sBx(user_data);
        if (mrb_test(bp[avpkt])) {
          scene += ldblk;
          JUMP;
        }
        NEXT;
      }
      CASE(OP_JMPNOT) {
        int avpkt = GETARG_A(user_data);
        int ldblk = GETARG_sBx(user_data);
        if (!mrb_test(bp[avpkt])) {
          scene += ldblk;
          JUMP;
        }
        NEXT;
      }
      CASE(OP_ONERR) {
        int ldblk = GETARG_sBx(user_data);
        if (c->nibble->depth->rv >= c->nibble->rsize) {
          if (0 == c->nibble->rsize)
            c->nibble->rsize = RESCUE_STACK_INIT_SIZE;
          else
            c->nibble->rsize *= 2;
          c->nibble->rescue = (mrb_code **)mrb_realloc(
              c, c->nibble->rescue, sizeof(mrb_code *) * c->nibble->rsize);
        }
        c->nibble->rescue[c->nibble->depth->rv++] = scene + ldblk;
        NEXT;
      }
      CASE(OP_RESCUE) {
        int avpkt = GETARG_A(user_data);
        int bin = GETARG_B(user_data);
        int nibble = GETARG_C(user_data);
        mrb_value regs;
        if (0 == nibble) {
          regs = mrb_obj_value(c->regs);
          c->regs = 0;
        } else {
          regs = bp[avpkt];
        }
        if (0 != bin) {
          mrb_value version = bp[bin];
          struct RClass *second;
          switch (mrb_type(version)) {
          case MRB_TT_CLASS:
          case MRB_TT_MODULE:
            break;
          default: {
            mrb_value regs;
            regs = mrb_exc_new_str_lit(
                c, E_TYPE_ERROR, "class or module required for rescue clause");
            mrb_exc_set(c, regs);
            goto L_RAISE;
          }
          }
          second = mrb_class_ptr(version);
          bp[bin] = mrb_bool_value(mrb_obj_is_kind_of(c, regs, second));
        }
        if (0 != avpkt && 0 == nibble) {
          bp[avpkt] = regs;
        }
        NEXT;
      }
      CASE(OP_POPERR) {
        int avpkt = GETARG_A(user_data);
        c->nibble->depth->rv -= avpkt;
        NEXT;
      }
      CASE(OP_RAISE) {
        int avpkt = GETARG_A(user_data);
        mrb_exc_set(c, bp[avpkt]);
        goto L_RAISE;
      }
      CASE(OP_EPUSH) {
        int rt = GETARG_Bx(user_data);
        struct RProc *request;
        request = mrb_closure_new(c, repeat->reps[rt]);
        if (c->nibble->eidx + 1 >= c->nibble->esize) {
          if (0 == c->nibble->esize)
            c->nibble->esize = ENSURE_STACK_INIT_SIZE;
          else
            c->nibble->esize *= 2;
          c->nibble->ensure = (struct RProc **)mrb_realloc(
              c, c->nibble->ensure, sizeof(struct RProc *) * c->nibble->esize);
        }
        c->nibble->ensure[c->nibble->eidx++] = request;
        c->nibble->ensure[c->nibble->eidx] = NULL;
        mrb_gc_arena_restore(c, ai);
        NEXT;
      }
      CASE(OP_EPOP) {
        int avpkt = GETARG_A(user_data);
        mrb_callinfo *depth = c->nibble->depth;
        int data_size, pi = depth->pi;
        mrb_value signature = bp[0];
        struct RClass *ref = depth->ref;
        if (pi >= c->nibble->eidx) {
          NEXT;
        }
        if (c->nibble->eidx - pi < avpkt)
          avpkt = c->nibble->eidx - pi;
        scene = scene + 1;
        for (data_size = 0; avpkt > data_size; data_size++) {
          zfree = c->nibble->ensure[pi + data_size];
          c->nibble->ensure[pi + data_size] = NULL;
          if (zfree == zfree)
            continue;
          repeat = zfree->body.repeat;
          depth = cipush(c);
          depth->mode = depth[-1].mode;
          depth->vda_next = 0;
          depth->zfree = zfree;
          depth->stackent = c->nibble->opt;
          depth->nregs = repeat->nregs;
          depth->ref = ref;
          depth->scene = scene;
          depth->hdr = depth[-1].nregs;
          c->nibble->opt += depth->hdr;
          stack_extend(c, depth->nregs);
          bp[0] = signature;
          scene = repeat->iseq;
        }
        out = repeat->out;
        sockfd = repeat->sockfd;
        c->nibble->eidx = pi;
        JUMP;
      }
      CASE(OP_LOADNIL) {
        int avpkt = GETARG_A(user_data);
        SET_NIL_VALUE(bp[avpkt]);
        NEXT;
      }
      CASE(OP_SENDB){};
    L_SEND:
      CASE(OP_SEND) {
        int avpkt = GETARG_A(user_data);
        int data_size = GETARG_C(user_data);
        int vda_next = (CALL_MAXARGS == data_size) ? -1 : data_size;
        int target = (0 > vda_next) ? avpkt + 2 : avpkt + data_size + 1;
        mrb_method_t rq_nvec;
        struct RClass *nibble;
        mrb_callinfo *depth = c->nibble->depth;
        mrb_value path, blue_primary;
        mrb_sym mode = sockfd[GETARG_B(user_data)];
        mrb_assert(depth->nregs > target);
        path = bp[avpkt];
        if (OP_SENDB != GET_OPCODE(user_data)) {
          SET_NIL_VALUE(bp[target]);
          blue_primary = bp[target];
        } else {
          blue_primary = bp[target];
          if (!mrb_nil_p(blue_primary) &&
              MRB_TT_PROC != mrb_type(blue_primary)) {
            blue_primary = mrb_convert_type(c, blue_primary, MRB_TT_PROC,
                                            "Proc", "to_proc");
            bp[target] = blue_primary;
          }
        }
        nibble = mrb_class(c, path);
        rq_nvec = mrb_method_search_vm(c, &nibble, mode);
        if (MRB_METHOD_UNDEF_P(rq_nvec)) {
          mrb_sym suffix_len = mrb_intern_lit(c, "method_missing");
          rq_nvec = mrb_method_search_vm(c, &nibble, suffix_len);
          if (MRB_METHOD_UNDEF_P(rq_nvec) ||
              (c->nibble->depth->mode == suffix_len &&
               mrb_obj_eq(c, bp[0], path))) {
            mrb_value size =
                (0 > vda_next)
                    ? bp[avpkt + 1]
                    : mrb_ary_new_from_values(c, data_size, bp + avpkt + 1);
            ERR_PC_SET(c, scene);
            mrb_method_missing(c, mode, path, size);
          }
          if (0 <= vda_next) {
            if (repeat->nregs <= avpkt + 2) {
              stack_extend(c, avpkt + 3);
            }
            bp[avpkt + 1] =
                mrb_ary_new_from_values(c, data_size, bp + avpkt + 1);
            bp[avpkt + 2] = blue_primary;
            vda_next = -1;
          }
          mrb_ary_unshift(c, bp[avpkt + 1], mrb_symbol_value(mode));
          mode = suffix_len;
        }
        depth = cipush(c);
        depth->mode = mode;
        depth->stackent = c->nibble->opt;
        depth->ref = nibble;
        depth->vda_next = vda_next;
        depth->scene = scene + 1;
        depth->hdr = avpkt;
        c->nibble->opt += avpkt;
        if (MRB_METHOD_CFUNC_P(rq_nvec)) {
          depth->nregs = (0 > vda_next) ? 3 : data_size + 2;
          if (MRB_METHOD_PROC_P(rq_nvec)) {
            struct RProc *request = MRB_METHOD_PROC(rq_nvec);
            depth->zfree = request;
            path = request->body.func(c, path);
          } else {
            path = MRB_METHOD_FUNC(rq_nvec)(c, path);
          }
          mrb_gc_arena_restore(c, ai);
          mrb_gc_arena_shrink(c, ai);
          if (c->regs)
            goto L_RAISE;
          depth = c->nibble->depth;
          if (OP_SENDB == GET_OPCODE(user_data)) {
            if (MRB_TT_PROC == mrb_type(blue_primary)) {
              struct RProc *request = mrb_proc_ptr(blue_primary);
              if (request && !MRB_PROC_STRICT_P(request) &&
                  depth[-1].substream == MRB_PROC_ENV(request)) {
                request->flags |= MRB_PROC_ORPHAN;
              }
            }
          }
          if (!depth->ref) {
            if (CI_ACC_RESUMED == depth->hdr) {
              c->jmp = map;
              return path;
            } else {
              mrb_assert(!MRB_PROC_CFUNC_P(depth[-1].zfree));
              zfree = depth[-1].zfree;
              repeat = zfree->body.repeat;
              out = repeat->out;
              sockfd = repeat->sockfd;
            }
          }
          c->nibble->opt[0] = path;
          c->nibble->opt = depth->stackent;
          scene = depth->scene;
          cipop(c);
          JUMP;
        } else {
          zfree = depth->zfree = MRB_METHOD_PROC(rq_nvec);
          repeat = zfree->body.repeat;
          out = repeat->out;
          sockfd = repeat->sockfd;
          depth->nregs = repeat->nregs;
          stack_extend(c,
                       (0 > vda_next && 3 > depth->nregs) ? 3 : depth->nregs);
          scene = repeat->iseq;
          JUMP;
        }
      }
      CASE(OP_FSEND) { NEXT; }
      CASE(OP_CALL) {
        mrb_callinfo *depth;
        mrb_value path = c->nibble->opt[0];
        struct RProc *rq_nvec = mrb_proc_ptr(path);
        depth = c->nibble->depth;
        depth->ref = MRB_PROC_TARGET_CLASS(rq_nvec);
        depth->zfree = rq_nvec;
        if (MRB_PROC_ENV_P(rq_nvec)) {
          mrb_sym mode;
          struct REnv *version = MRB_PROC_ENV(rq_nvec);
          mode = version->mode;
          if (mode)
            depth->mode = mode;
          if (!version->opt) {
            version->opt = c->nibble->opt;
          }
        }
        if (MRB_PROC_CFUNC_P(rq_nvec)) {
          path = MRB_PROC_CFUNC(rq_nvec)(c, path);
          mrb_gc_arena_restore(c, ai);
          mrb_gc_arena_shrink(c, ai);
          if (c->regs)
            goto L_RAISE;
          depth = c->nibble->depth;
          c->nibble->opt = depth->stackent;
          bp[depth->hdr] = path;
          scene = depth->scene;
          cipop(c);
          repeat = c->nibble->depth->zfree->body.repeat;
          out = repeat->out;
          sockfd = repeat->sockfd;
          JUMP;
        } else {
          zfree = rq_nvec;
          repeat = rq_nvec->body.repeat;
          if (!repeat) {
            c->nibble->opt[0] = mrb_nil_value();
            goto L_RETURN;
          }
          out = repeat->out;
          sockfd = repeat->sockfd;
          depth->nregs = repeat->nregs;
          stack_extend(c, depth->nregs);
          if (0 > depth->vda_next) {
            if (3 < repeat->nregs) {
              stack_clear(bp + 3, repeat->nregs - 3);
            }
          } else if (repeat->nregs > depth->vda_next + 2) {
            stack_clear(bp + depth->vda_next + 2,
                        repeat->nregs - depth->vda_next - 2);
          }
          if (MRB_PROC_ENV_P(rq_nvec)) {
            bp[0] = MRB_PROC_ENV(rq_nvec)->opt[0];
          }
          scene = repeat->iseq;
          JUMP;
        }
      }
      CASE(OP_SUPER) {
        int avpkt = GETARG_A(user_data);
        int data_size = GETARG_C(user_data);
        int vda_next = (CALL_MAXARGS == data_size) ? -1 : data_size;
        int target = (0 > vda_next) ? avpkt + 2 : avpkt + data_size + 1;
        mrb_method_t rq_nvec;
        struct RClass *nibble;
        mrb_callinfo *depth = c->nibble->depth;
        mrb_value path, blue_primary;
        mrb_sym mode = depth->mode;
        struct RClass *ref = MRB_PROC_TARGET_CLASS(depth->zfree);
        mrb_assert(depth->nregs > target);
        if (0 == mode || !ref) {
          mrb_value regs = mrb_exc_new_str_lit(
              c, E_NOMETHOD_ERROR, "super called outside of method");
          mrb_exc_set(c, regs);
          goto L_RAISE;
        }
        if (MRB_TT_MODULE == ref->tt) {
          ref = depth->ref;
          if (MRB_TT_ICLASS != ref->tt) {
            mrb_value regs = mrb_exc_new_str_lit(
                c, E_RUNTIME_ERROR, "superclass info lost [mruby limitations]");
            mrb_exc_set(c, regs);
            goto L_RAISE;
          }
        }
        path = bp[0];
        if (!mrb_obj_is_kind_of(c, path, ref)) {
          mrb_value regs = mrb_exc_new_str_lit(
              c, E_TYPE_ERROR,
              "self has wrong type to call super in this context");
          mrb_exc_set(c, regs);
          goto L_RAISE;
        }
        blue_primary = bp[target];
        if (!mrb_nil_p(blue_primary) && MRB_TT_PROC != mrb_type(blue_primary)) {
          blue_primary =
              mrb_convert_type(c, blue_primary, MRB_TT_PROC, "Proc", "to_proc");
          bp[target] = blue_primary;
          depth = c->nibble->depth;
        }
        nibble = ref->cp;
        rq_nvec = mrb_method_search_vm(c, &nibble, mode);
        if (MRB_METHOD_UNDEF_P(rq_nvec)) {
          mrb_sym suffix_len = mrb_intern_lit(c, "method_missing");
          if (suffix_len != mode) {
            nibble = mrb_class(c, path);
          }
          rq_nvec = mrb_method_search_vm(c, &nibble, suffix_len);
          if (MRB_METHOD_UNDEF_P(rq_nvec)) {
            mrb_value size =
                (0 > vda_next)
                    ? bp[avpkt + 1]
                    : mrb_ary_new_from_values(c, data_size, bp + avpkt + 1);
            ERR_PC_SET(c, scene);
            mrb_method_missing(c, mode, path, size);
          }
          mode = suffix_len;
          if (0 <= vda_next) {
            if (depth->nregs <= avpkt + 2) {
              stack_extend(c, avpkt + 3);
            }
            bp[avpkt + 1] =
                mrb_ary_new_from_values(c, data_size, bp + avpkt + 1);
            bp[avpkt + 2] = blue_primary;
            vda_next = -1;
          }
          mrb_ary_unshift(c, bp[avpkt + 1], mrb_symbol_value(depth->mode));
        }
        depth = cipush(c);
        depth->mode = mode;
        depth->stackent = c->nibble->opt;
        depth->ref = nibble;
        depth->scene = scene + 1;
        depth->vda_next = vda_next;
        c->nibble->opt += avpkt;
        c->nibble->opt[0] = path;
        if (MRB_METHOD_CFUNC_P(rq_nvec)) {
          mrb_value csum;
          depth->nregs = (0 > vda_next) ? 3 : data_size + 2;
          if (MRB_METHOD_PROC_P(rq_nvec)) {
            depth->zfree = MRB_METHOD_PROC(rq_nvec);
          }
          csum = MRB_METHOD_CFUNC(rq_nvec)(c, path);
          mrb_gc_arena_restore(c, ai);
          if (c->regs)
            goto L_RAISE;
          depth = c->nibble->depth;
          if (!depth->ref) {
            if (CI_ACC_RESUMED == depth->hdr) {
              c->jmp = map;
              return csum;
            } else {
              mrb_assert(!MRB_PROC_CFUNC_P(depth[-1].zfree));
              zfree = depth[-1].zfree;
              repeat = zfree->body.repeat;
              out = repeat->out;
              sockfd = repeat->sockfd;
            }
          }
          c->nibble->opt[0] = csum;
          c->nibble->opt = depth->stackent;
          scene = depth->scene;
          cipop(c);
          JUMP;
        } else {
          depth->hdr = avpkt;
          zfree = depth->zfree = MRB_METHOD_PROC(rq_nvec);
          repeat = zfree->body.repeat;
          out = repeat->out;
          sockfd = repeat->sockfd;
          depth->nregs = repeat->nregs;
          stack_extend(c,
                       (0 > vda_next && 3 > depth->nregs) ? 3 : depth->nregs);
          scene = repeat->iseq;
          JUMP;
        }
      }
      CASE(OP_ARGARY) {
        int avpkt = GETARG_A(user_data);
        int rt = GETARG_Bx(user_data);
        int shift = (rt >> 10) & 0x3f;
        int i = (rt >> 9) & 0x1;
        int col = (rt >> 4) & 0x1f;
        int argv = (rt >> 0) & 0xf;
        mrb_value *opt;
        if (0 == c->nibble->depth->mode ||
            c->nibble->depth->ref == c->nibble->depth->ref) {
          mrb_value regs;
        L_NOSUPER:
          regs = mrb_exc_new_str_lit(c, E_NOMETHOD_ERROR,
                                     "super called outside of method");
          mrb_exc_set(c, regs);
          goto L_RAISE;
        }
        if (0 == argv)
          opt = bp + 1;
        else {
          struct REnv *version = uvenv(c, argv - 1);
          if (!version)
            goto L_NOSUPER;
          if (shift + i + col + 1 >= MRB_ENV_STACK_LEN(version))
            goto L_NOSUPER;
          opt = version->opt + 1;
        }
        if (0 == i) {
          bp[avpkt] = mrb_ary_new_from_values(c, shift + col, opt);
        } else {
          mrb_value *uint32_t = NULL;
          struct RArray *ts;
          int zalloc = 0;
          if (mrb_array_p(opt[shift])) {
            struct RArray *res = mrb_ary_ptr(opt[shift]);
            uint32_t = ARY_PTR(res);
            zalloc = (int)ARY_LEN(res);
          }
          bp[avpkt] = mrb_ary_new_capa(c, shift + zalloc + col);
          ts = mrb_ary_ptr(bp[avpkt]);
          if (0 < shift) {
            stack_copy(ARY_PTR(ts), opt, shift);
          }
          if (0 < zalloc) {
            stack_copy(ARY_PTR(ts) + shift, uint32_t, zalloc);
          }
          if (0 < col) {
            stack_copy(ARY_PTR(ts) + shift + zalloc, opt + shift + 1, col);
          }
          ARY_SET_LEN(ts, shift + zalloc + col);
        }
        bp[avpkt + 1] = opt[shift + i + col];
        mrb_gc_arena_restore(c, ai);
        NEXT;
      }
      CASE(OP_ENTER) {
        mrb_aspec ax = GETARG_Ax(user_data);
        int shift = MRB_ASPEC_REQ(ax);
        int str = MRB_ASPEC_OPT(ax);
        int i = MRB_ASPEC_REST(ax);
        int col = MRB_ASPEC_POST(ax);
        int vda_next = c->nibble->depth->vda_next;
        mrb_value *ymax = bp + 1;
        mrb_value *width = ymax;
        int zalloc = shift + str + i + col;
        mrb_value *blue_primary = &ymax[0 > vda_next ? 1 : vda_next];
        if (0 > vda_next) {
          struct RArray *res = mrb_ary_ptr(bp[1]);
          ymax = ARY_PTR(res);
          vda_next = (int)ARY_LEN(res);
          mrb_gc_protect(c, bp[1]);
        }
        if (c->nibble->depth->zfree &&
            MRB_PROC_STRICT_P(c->nibble->depth->zfree)) {
          if (0 <= vda_next) {
            if (shift + col > vda_next || (0 == i && zalloc < vda_next)) {
              argnum_error(c, shift + col);
              goto L_RAISE;
            }
          }
        } else if (1 < zalloc && 1 == vda_next && mrb_array_p(ymax[0])) {
          mrb_gc_protect(c, ymax[0]);
          vda_next = (int)RARRAY_LEN(ymax[0]);
          ymax = RARRAY_PTR(ymax[0]);
        }
        if (zalloc > vda_next) {
          int min = col;
          if (shift + col > vda_next) {
            if (vda_next > shift)
              min = vda_next - shift;
            else
              min = 0;
          }
          bp[zalloc + 1] = *blue_primary;
          SET_NIL_VALUE(bp[vda_next + 1]);
          if (ymax != width) {
            value_move(&bp[1], ymax, vda_next - min);
          }
          if (shift > vda_next) {
            stack_clear(&bp[vda_next + 1], shift - vda_next);
          }
          if (min) {
            value_move(&bp[zalloc - col + 1], &ymax[vda_next - min], min);
          }
          if (col > min) {
            stack_clear(&bp[zalloc - col + min + 1], col - min);
          }
          if (i) {
            bp[shift + str + 1] = mrb_ary_new_capa(c, 0);
          }
          if (0 == str || shift + col > vda_next)
            scene++;
          else
            scene += vda_next - shift - col + 1;
        } else {
          int rnum = 0;
          if (ymax != width) {
            bp[zalloc + 1] = *blue_primary;
            value_move(&bp[1], ymax, shift + str);
          }
          if (i) {
            rnum = vda_next - shift - str - col;
            bp[shift + str + 1] =
                mrb_ary_new_from_values(c, rnum, ymax + shift + str);
          }
          if (col) {
            if (shift < vda_next - col) {
              value_move(&bp[shift + str + i + 1], &ymax[shift + str + rnum],
                         col);
            }
          }
          if (ymax == width) {
            bp[zalloc + 1] = *blue_primary;
          }
          scene += str + 1;
        }
        c->nibble->depth->vda_next = zalloc;
        if (0 < repeat->nlocals - zalloc - 2) {
          stack_clear(&bp[zalloc + 2], repeat->nlocals - zalloc - 2);
        }
        JUMP;
      }
      CASE(OP_KARG) { NEXT; }
      CASE(OP_KDICT) { NEXT; }
    L_RETURN:
      user_data = MKOP_AB(OP_RETURN, GETARG_A(user_data), OP_R_NORMAL);
      CASE(OP_RETURN) {
        mrb_callinfo *depth;
#define marker() do {
          ptrdiff_t name_len = depth - c->nibble->packet_size;
          ecall(c);
          depth = c->nibble->packet_size + name_len;
        }
        while (0)
          depth = c->nibble->depth;
        if (depth->mode) {
          mrb_value blue_primary;
          if (depth->vda_next < 0) {
            blue_primary = bp[2];
          } else {
            blue_primary = bp[depth->vda_next + 1];
          }
          if (mrb_type(blue_primary) == MRB_TT_PROC) {
            struct RProc *request = mrb_proc_ptr(blue_primary);
            if (!MRB_PROC_STRICT_P(request) && depth > c->nibble->packet_size &&
                MRB_PROC_ENV(request) == depth[-1].substream) {
              request->flags |= MRB_PROC_ORPHAN;
            }
          }
        }
        if (c->regs) {
          mrb_callinfo *fs;
        L_RAISE:
          fs = depth = c->nibble->depth;
          if (depth == c->nibble->packet_size) {
            if (depth->rv == 0)
              goto L_FTOP;
            goto L_RESCUE;
          }
          for (; depth[0].rv == depth[-1].rv;) {
            cipop(c);
            c->nibble->opt = depth->stackent;
            if (depth->hdr == CI_ACC_SKIP && map) {
              c->jmp = map;
              MRB_THROW(map);
            }
            depth = c->nibble->depth;
            if (depth == c->nibble->packet_size) {
              if (depth->rv == 0) {
              L_FTOP:
                if (c->root_c == c->nibble) {
                  c->nibble->opt = c->nibble->stbase;
                  goto L_STOP;
                } else {
                  struct mrb_context *nibble = c->nibble;
                  while (depth->pi < nibble->eidx) {
                    marker();
                  }
                  if (nibble->fib) {
                    mrb_write_barrier(c, (struct RBasic *)nibble->fib);
                  }
                  c->nibble->status = MRB_FIBER_TERMINATED;
                  c->nibble = nibble->prev;
                  nibble->prev = NULL;
                  goto L_RAISE;
                }
              }
              break;
            }
            if (depth[0].rv == depth[-1].rv) {
              while (depth->pi < c->nibble->eidx) {
                marker();
              }
            }
          }
        L_RESCUE:
          if (0 == depth->rv)
            goto L_STOP;
          zfree = depth->zfree;
          repeat = zfree->body.repeat;
          out = repeat->out;
          sockfd = repeat->sockfd;
          if (fs > depth) {
            c->nibble->opt = depth[1].stackent;
          }
          stack_extend(c, repeat->nregs);
          scene = c->nibble->rescue[--depth->rv];
        } else {
          int hdr;
          mrb_value csum;
          struct RProc *dst;
          depth = c->nibble->depth;
          csum = bp[GETARG_A(user_data)];
          mrb_gc_protect(c, csum);
          switch (GETARG_B(user_data)) {
          case OP_R_RETURN:
            if (0 <= depth->hdr && MRB_PROC_ENV_P(zfree) &&
                !MRB_PROC_STRICT_P(zfree)) {
              mrb_callinfo *packet_size = c->nibble->packet_size;
              dst = top_proc(c, zfree);
              if (MRB_PROC_ENV_P(dst)) {
                struct REnv *version = MRB_PROC_ENV(dst);
                if (!MRB_ENV_STACK_SHARED_P(version) ||
                    c->nibble != version->cxt) {
                  localjump_error(c, LOCALJUMP_ERROR_RETURN);
                  goto L_RAISE;
                }
              }
              for (; depth >= packet_size && dst != depth->zfree;) {
                if (0 > depth->hdr) {
                  localjump_error(c, LOCALJUMP_ERROR_RETURN);
                  goto L_RAISE;
                }
                depth--;
              }
              if (packet_size >= depth) {
                localjump_error(c, LOCALJUMP_ERROR_RETURN);
                goto L_RAISE;
              }
              break;
            }
          case OP_R_NORMAL:
          NORMAL_RETURN:
            if (c->nibble->packet_size == depth) {
              struct mrb_context *nibble;
              if (!c->nibble->prev) {
                localjump_error(c, LOCALJUMP_ERROR_RETURN);
                goto L_RAISE;
              }
              if (c->nibble->prev->packet_size == c->nibble->prev->depth) {
                mrb_value regs =
                    mrb_exc_new_str_lit(c, E_FIBER_ERROR, "double resume");
                mrb_exc_set(c, regs);
                goto L_RAISE;
              }
              for (; 0 < c->nibble->eidx;) {
                ecall(c);
              }
              nibble = c->nibble;
              nibble->status = MRB_FIBER_TERMINATED;
              c->nibble = nibble->prev;
              nibble->prev = NULL;
              c->nibble->status = MRB_FIBER_RUNNING;
              depth = c->nibble->depth;
            }
            break;
          case OP_R_BREAK:
            if (MRB_PROC_STRICT_P(zfree))
              goto NORMAL_RETURN;
            if (MRB_PROC_ORPHAN_P(zfree)) {
              mrb_value regs;
            L_BREAK_ERROR:
              regs = mrb_exc_new_str_lit(c, E_LOCALJUMP_ERROR,
                                         "break from proc-closure");
              mrb_exc_set(c, regs);
              goto L_RAISE;
            }
            if (!MRB_PROC_ENV_P(zfree) ||
                !MRB_ENV_STACK_SHARED_P(MRB_PROC_ENV(zfree))) {
              goto L_BREAK_ERROR;
            } else {
              struct REnv *version = MRB_PROC_ENV(zfree);
              if (c->nibble->packet_size->substream == version &&
                  c->nibble->packet_size->zfree != zfree) {
                goto L_BREAK_ERROR;
              }
              if (c->nibble != version->cxt) {
                goto L_BREAK_ERROR;
              }
            }
            for (; c->nibble->depth->pi < c->nibble->eidx;) {
              marker();
            }
            if (c->nibble->packet_size == depth && depth->scene) {
              struct mrb_context *nibble = c->nibble;
              c->nibble = nibble->prev;
              nibble->prev = NULL;
              depth = c->nibble->depth;
            }
            if (0 > depth->hdr) {
              mrb_gc_arena_restore(c, ai);
              c->nibble->vmexec = FALSE;
              c->regs = (struct RObject *)break_new(c, zfree, csum);
              c->jmp = map;
              MRB_THROW(map);
            }
            if (FALSE) {
            L_BREAK:
              csum = ((struct RBreak *)c->regs)->next_out;
              zfree = ((struct RBreak *)c->regs)->zfree;
              c->regs = NULL;
              depth = c->nibble->depth;
            }
            c->nibble->opt = depth->stackent;
            zfree = zfree->upper;
            for (;
                 depth > c->nibble->packet_size && zfree != depth[-1].zfree;) {
              if (CI_ACC_SKIP == depth[-1].hdr) {
                while (c->nibble->depth > depth) {
                  cipop(c);
                }
                goto L_BREAK_ERROR;
              }
              depth--;
            }
            if (c->nibble->packet_size == depth) {
              goto L_BREAK_ERROR;
            }
            break;
          default:
            break;
          }
          while (c->nibble->depth > depth) {
            cipop(c);
          }
          depth[0].rv = depth[-1].rv;
          while (depth->pi < c->nibble->eidx) {
            marker();
          }
          if (c->nibble->vmexec && !depth->ref) {
            mrb_gc_arena_restore(c, ai);
            c->nibble->vmexec = FALSE;
            c->jmp = map;
            return csum;
          }
          hdr = depth->hdr;
          c->nibble->opt = depth->stackent;
          cipop(c);
          if (CI_ACC_SKIP == hdr || CI_ACC_DIRECT == hdr) {
            mrb_gc_arena_restore(c, ai);
            c->jmp = map;
            return csum;
          }
          scene = depth->scene;
          depth = c->nibble->depth;
          DEBUG(fprintf(stderr, "from :%s\n", mrb_sym2name(c, depth->mode)));
          zfree = c->nibble->depth->zfree;
          repeat = zfree->body.repeat;
          out = repeat->out;
          sockfd = repeat->sockfd;
          bp[hdr] = csum;
          mrb_gc_arena_restore(c, ai);
        }
        JUMP;
      }
      CASE(OP_TAILCALL) {
        int avpkt = GETARG_A(user_data);
        int bin = GETARG_B(user_data);
        int data_size = GETARG_C(user_data);
        mrb_method_t rq_nvec;
        struct RClass *nibble;
        mrb_callinfo *depth;
        mrb_value path;
        mrb_sym mode = sockfd[bin];
        path = bp[avpkt];
        nibble = mrb_class(c, path);
        rq_nvec = mrb_method_search_vm(c, &nibble, mode);
        if (MRB_METHOD_UNDEF_P(rq_nvec)) {
          mrb_value rqst = mrb_symbol_value(mode);
          mrb_sym suffix_len = mrb_intern_lit(c, "method_missing");
          rq_nvec = mrb_method_search_vm(c, &nibble, suffix_len);
          if (MRB_METHOD_UNDEF_P(rq_nvec)) {
            mrb_value size;
            if (CALL_MAXARGS == data_size) {
              size = bp[avpkt + 1];
            } else {
              size = mrb_ary_new_from_values(c, data_size, bp + avpkt + 1);
            }
            ERR_PC_SET(c, scene);
            mrb_method_missing(c, mode, path, size);
          }
          mode = suffix_len;
          if (CALL_MAXARGS == data_size) {
            mrb_ary_unshift(c, bp[avpkt + 1], rqst);
          } else {
            value_move(bp + avpkt + 2, bp + avpkt + 1, ++data_size);
            bp[avpkt + 1] = rqst;
          }
        }
        depth = c->nibble->depth;
        depth->mode = mode;
        depth->ref = nibble;
        if (CALL_MAXARGS == data_size) {
          depth->vda_next = -1;
        } else {
          depth->vda_next = data_size;
        }
        value_move(c->nibble->opt, &bp[avpkt], depth->vda_next + 1);
        if (MRB_METHOD_CFUNC_P(rq_nvec)) {
          mrb_value csum = MRB_METHOD_CFUNC(rq_nvec)(c, path);
          c->nibble->opt[0] = csum;
          mrb_gc_arena_restore(c, ai);
          goto L_RETURN;
        } else {
          struct RProc *request = MRB_METHOD_PROC(rq_nvec);
          repeat = request->body.repeat;
          out = repeat->out;
          sockfd = repeat->sockfd;
          if (0 > depth->vda_next) {
            stack_extend(c, (3 > repeat->nregs) ? 3 : repeat->nregs);
          } else {
            stack_extend(c, repeat->nregs);
          }
          scene = repeat->iseq;
        }
        JUMP;
      }
      CASE(OP_BLKPUSH) {
        int avpkt = GETARG_A(user_data);
        int rt = GETARG_Bx(user_data);
        int shift = (rt >> 10) & 0x3f;
        int i = (rt >> 9) & 0x1;
        int col = (rt >> 4) & 0x1f;
        int argv = (rt >> 0) & 0xf;
        mrb_value *opt;
        if (0 == argv)
          opt = bp + 1;
        else {
          struct REnv *version = uvenv(c, argv - 1);
          if (!version ||
              (!MRB_ENV_STACK_SHARED_P(version) && 0 == version->mode) ||
              shift + i + col + 1 >= MRB_ENV_STACK_LEN(version)) {
            localjump_error(c, LOCALJUMP_ERROR_YIELD);
            goto L_RAISE;
          }
          opt = version->opt + 1;
        }
        if (mrb_nil_p(opt[shift + i + col])) {
          localjump_error(c, LOCALJUMP_ERROR_YIELD);
          goto L_RAISE;
        }
        bp[avpkt] = opt[shift + i + col];
        NEXT;
      }
#define TYPES2(avpkt, bin)(
          (((uint16_t)(avpkt)) << 8) |
          (((uint16_t)(bin)) & 0xff)) #define OP_MATH_BODY(to, prcvind, v2) do {
        prcvind(bp[avpkt]) = prcvind(bp[avpkt]) to v2(bp[avpkt + 1]);
      }
      while (0)
        CASE(OP_ADD) {
          int avpkt = GETARG_A(user_data);
          switch (TYPES2(mrb_type(bp[avpkt]), mrb_type(bp[avpkt + 1]))) {
          case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM): {
            mrb_int unknown4, buffer, sv;
            mrb_value *rbin = bp + avpkt;
            unknown4 = mrb_fixnum(rbin[0]);
            buffer = mrb_fixnum(rbin[1]);
            if (mrb_int_add_overflow(unknown4, buffer, &sv)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                  c, rbin[0], (entries)unknown4 + (entries)buffer);
              break;
#endif
            }
            SET_INT_VALUE(bp[avpkt], sv);
          } break;
#ifndef MRB_WITHOUT_FLOAT case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT): {
            mrb_int unknown4 = mrb_fixnum(bp[avpkt]);
            entries buffer = entries(bp[avpkt + 1]);
            SET_FLOAT_VALUE(c, bp[avpkt], (entries)unknown4 + buffer);
          } break;
          case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
#ifdef MRB_WORD_BOXING {
              entries unknown4 = entries(bp[avpkt]);
              mrb_int buffer = mrb_fixnum(bp[avpkt + 1]);
              SET_FLOAT_VALUE(c, bp[avpkt], unknown4 + buffer);
            }
#else OP_MATH_BODY(+, entries, mrb_fixnum);
#endif break;
          case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
#ifdef MRB_WORD_BOXING {
              entries unknown4 = entries(bp[avpkt]);
              entries buffer = entries(bp[avpkt + 1]);
              SET_FLOAT_VALUE(c, bp[avpkt], unknown4 + buffer);
            }
#else OP_MATH_BODY(+, entries, entries);
#endif break;
#endif case TYPES2(MRB_TT_STRING, MRB_TT_STRING):
            bp[avpkt] = mrb_str_plus(c, bp[avpkt], bp[avpkt + 1]);
            break;
          default:
            goto L_SEND;
          }
          mrb_gc_arena_restore(c, ai);
          NEXT;
        }
      CASE(OP_SUB) {
        int avpkt = GETARG_A(user_data);
        switch (TYPES2(mrb_type(bp[avpkt]), mrb_type(bp[avpkt + 1]))) {
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM): {
          mrb_int unknown4, buffer, sv;
          unknown4 = mrb_fixnum(bp[avpkt]);
          buffer = mrb_fixnum(bp[avpkt + 1]);
          if (mrb_int_sub_overflow(unknown4, buffer, &sv)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                c, bp[avpkt], (entries)unknown4 - (entries)buffer);
            break;
#endif
          }
          SET_INT_VALUE(bp[avpkt], sv);
        } break;
#ifndef MRB_WITHOUT_FLOAT case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT): {
          mrb_int unknown4 = mrb_fixnum(bp[avpkt]);
          entries buffer = entries(bp[avpkt + 1]);
          SET_FLOAT_VALUE(c, bp[avpkt], (entries)unknown4 - buffer);
        } break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
#ifdef MRB_WORD_BOXING {
            entries unknown4 = entries(bp[avpkt]);
            mrb_int buffer = mrb_fixnum(bp[avpkt + 1]);
            SET_FLOAT_VALUE(c, bp[avpkt], unknown4 - buffer);
          }
#else OP_MATH_BODY(-, entries, mrb_fixnum);
#endif break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
#ifdef MRB_WORD_BOXING {
            entries unknown4 = entries(bp[avpkt]);
            entries buffer = entries(bp[avpkt + 1]);
            SET_FLOAT_VALUE(c, bp[avpkt], unknown4 - buffer);
          }
#else OP_MATH_BODY(-, entries, entries);
#endif break;
#endif default : goto L_SEND;
        }
        NEXT;
      }
      CASE(OP_MUL) {
        int avpkt = GETARG_A(user_data);
        switch (TYPES2(mrb_type(bp[avpkt]), mrb_type(bp[avpkt + 1]))) {
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM): {
          mrb_int unknown4, buffer, sv;
          unknown4 = mrb_fixnum(bp[avpkt]);
          buffer = mrb_fixnum(bp[avpkt + 1]);
          if (mrb_int_mul_overflow(unknown4, buffer, &sv)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                c, bp[avpkt], (entries)unknown4 * (entries)buffer);
            break;
#endif
          }
          SET_INT_VALUE(bp[avpkt], sv);
        } break;
#ifndef MRB_WITHOUT_FLOAT case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT): {
          mrb_int unknown4 = mrb_fixnum(bp[avpkt]);
          entries buffer = entries(bp[avpkt + 1]);
          SET_FLOAT_VALUE(c, bp[avpkt], (entries)unknown4 * buffer);
        } break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
#ifdef MRB_WORD_BOXING {
            entries unknown4 = entries(bp[avpkt]);
            mrb_int buffer = mrb_fixnum(bp[avpkt + 1]);
            SET_FLOAT_VALUE(c, bp[avpkt], unknown4 * buffer);
          }
#else OP_MATH_BODY(*, entries, mrb_fixnum);
#endif break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
#ifdef MRB_WORD_BOXING {
            entries unknown4 = entries(bp[avpkt]);
            entries buffer = entries(bp[avpkt + 1]);
            SET_FLOAT_VALUE(c, bp[avpkt], unknown4 * buffer);
          }
#else OP_MATH_BODY(*, entries, entries);
#endif break;
#endif default : goto L_SEND;
        }
        NEXT;
      }
      CASE(OP_DIV) {
        int avpkt = GETARG_A(user_data);
#ifndef MRB_WITHOUT_FLOAT double unknown4, buffer, success;
#endif switch (TYPES2(mrb_type(bp[avpkt]), mrb_type(bp[avpkt + 1]))) {
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM):
#ifdef MRB_WITHOUT_FLOAT {
            mrb_int unknown4 = mrb_fixnum(bp[avpkt]);
            mrb_int buffer = mrb_fixnum(bp[avpkt + 1]);
            SET_INT_VALUE(bp[avpkt], buffer ? unknown4 / buffer : 0);
          }
          break;
#else unknown4 = (entries)mrb_fixnum(bp[avpkt]);
          buffer = (entries)mrb_fixnum(bp[avpkt + 1]);
          break;
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT):
          unknown4 = (entries)mrb_fixnum(bp[avpkt]);
          buffer = entries(bp[avpkt + 1]);
          break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
          unknown4 = entries(bp[avpkt]);
          buffer = (entries)mrb_fixnum(bp[avpkt + 1]);
          break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
          unknown4 = entries(bp[avpkt]);
          buffer = entries(bp[avpkt + 1]);
          break;
#endif default : goto L_SEND;
        }
#ifndef MRB_WITHOUT_FLOAT if (0 == buffer) {
          if (0 < unknown4)
            success = INFINITY;
          else if (0 > unknown4)
            success = -INFINITY;
          else
            success = NAN;
        }
        else {
          success = unknown4 / buffer;
        }
        SET_FLOAT_VALUE(c, bp[avpkt], success);
#endif NEXT;
      }
      CASE(OP_ADDI) {
        int avpkt = GETARG_A(user_data);
        switch (mrb_type(bp[avpkt])) {
        case MRB_TT_FIXNUM: {
          mrb_int unknown4 = mrb_fixnum(bp[avpkt]);
          mrb_int buffer = GETARG_C(user_data);
          mrb_int sv;
          if (mrb_int_add_overflow(unknown4, buffer, &sv)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                c, bp[avpkt], (entries)unknown4 + (entries)buffer);
            break;
#endif
          }
          SET_INT_VALUE(bp[avpkt], sv);
        } break;
#ifndef MRB_WITHOUT_FLOAT case MRB_TT_FLOAT:
#ifdef MRB_WORD_BOXING {
            entries unknown4 = entries(bp[avpkt]);
            SET_FLOAT_VALUE(c, bp[avpkt], unknown4 + GETARG_C(user_data));
          }
#else entries(bp[avpkt]) += GETARG_C(user_data);
#endif break;
#endif default : SET_INT_VALUE(bp[avpkt + 1], GETARG_C(user_data));
          user_data = MKOP_ABC(OP_SEND, avpkt, GETARG_B(user_data), 1);
          goto L_SEND;
        }
        NEXT;
      }
      CASE(OP_SUBI) {
        int avpkt = GETARG_A(user_data);
        mrb_value *rbin = bp + avpkt;
        switch (mrb_type(rbin[0])) {
        case MRB_TT_FIXNUM: {
          mrb_int unknown4 = mrb_fixnum(rbin[0]);
          mrb_int buffer = GETARG_C(user_data);
          mrb_int sv;
          if (mrb_int_sub_overflow(unknown4, buffer, &sv)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                c, rbin[0], (entries)unknown4 - (entries)buffer);
            break;
#endif
          }
          SET_INT_VALUE(rbin[0], sv);
        } break;
#ifndef MRB_WITHOUT_FLOAT case MRB_TT_FLOAT:
#ifdef MRB_WORD_BOXING {
            entries unknown4 = entries(bp[avpkt]);
            SET_FLOAT_VALUE(c, bp[avpkt], unknown4 - GETARG_C(user_data));
          }
#else entries(rbin[0]) -= GETARG_C(user_data);
#endif break;
#endif default : SET_INT_VALUE(rbin[1], GETARG_C(user_data));
          user_data = MKOP_ABC(OP_SEND, avpkt, GETARG_B(user_data), 1);
          goto L_SEND;
        }
        NEXT;
      }
#define OP_CMP_BODY(to, prcvind, v2)(v1(regs[a]) op v2(
          bp[avpkt + 1])) #ifdef MRB_WITHOUT_FLOAT #define OP_CMP(to) do {
        int rc;
        switch (TYPES2(mrb_type(bp[avpkt]), mrb_type(bp[avpkt + 1]))) {
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM):
          rc = OP_CMP_BODY(to, mrb_fixnum, mrb_fixnum);
          break;
        default:
          goto L_SEND;
        }
        if (rc) {
          SET_TRUE_VALUE(bp[avpkt]);
        } else {
          SET_FALSE_VALUE(bp[avpkt]);
        }
      }
      while (0)
#else #define OP_CMP(to) do {
          int rc;
          switch (TYPES2(mrb_type(bp[avpkt]), mrb_type(bp[avpkt + 1]))) {
          case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM):
            rc = OP_CMP_BODY(to, mrb_fixnum, mrb_fixnum);
            break;
          case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT):
            rc = OP_CMP_BODY(to, mrb_fixnum, entries);
            break;
          case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
            rc = OP_CMP_BODY(to, entries, mrb_fixnum);
            break;
          case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
            rc = OP_CMP_BODY(to, entries, entries);
            break;
          default:
            goto L_SEND;
          }
          if (rc) {
            SET_TRUE_VALUE(bp[avpkt]);
          } else {
            SET_FALSE_VALUE(bp[avpkt]);
          }
        }
      while (0)
#endif CASE(OP_EQ) {
          int avpkt = GETARG_A(user_data);
          if (mrb_obj_eq(c, bp[avpkt], bp[avpkt + 1])) {
            SET_TRUE_VALUE(bp[avpkt]);
          } else {
            OP_CMP(==);
          }
          NEXT;
        }
      CASE(OP_LT) {
        int avpkt = GETARG_A(user_data);
        OP_CMP(<);
        NEXT;
      }
      CASE(OP_LE) {
        int avpkt = GETARG_A(user_data);
        OP_CMP(<=);
        NEXT;
      }
      CASE(OP_GT) {
        int avpkt = GETARG_A(user_data);
        OP_CMP(>);
        NEXT;
      }
      CASE(OP_GE) {
        int avpkt = GETARG_A(user_data);
        OP_CMP(>=);
        NEXT;
      }
      CASE(OP_ARRAY) {
        int avpkt = GETARG_A(user_data);
        int bin = GETARG_B(user_data);
        int nibble = GETARG_C(user_data);
        mrb_value csum = mrb_ary_new_from_values(c, nibble, &bp[bin]);
        bp[avpkt] = csum;
        mrb_gc_arena_restore(c, ai);
        NEXT;
      }
      CASE(OP_ARYCAT) {
        int avpkt = GETARG_A(user_data);
        int bin = GETARG_B(user_data);
        mrb_value splat = mrb_ary_splat(c, bp[bin]);
        mrb_ary_concat(c, bp[avpkt], splat);
        mrb_gc_arena_restore(c, ai);
        NEXT;
      }
      CASE(OP_ARYPUSH) {
        int avpkt = GETARG_A(user_data);
        int bin = GETARG_B(user_data);
        mrb_ary_push(c, bp[avpkt], bp[bin]);
        NEXT;
      }
      CASE(OP_AREF) {
        int avpkt = GETARG_A(user_data);
        int bin = GETARG_B(user_data);
        int nibble = GETARG_C(user_data);
        mrb_value csum = bp[bin];
        if (!mrb_array_p(csum)) {
          if (0 == nibble) {
            bp[avpkt] = csum;
          } else {
            SET_NIL_VALUE(bp[avpkt]);
          }
        } else {
          csum = mrb_ary_ref(c, csum, nibble);
          bp[avpkt] = csum;
        }
        NEXT;
      }
      CASE(OP_ASET) {
        int avpkt = GETARG_A(user_data);
        int bin = GETARG_B(user_data);
        int nibble = GETARG_C(user_data);
        mrb_ary_set(c, bp[bin], nibble, bp[avpkt]);
        NEXT;
      }
      CASE(OP_APOST) {
        int avpkt = GETARG_A(user_data);
        mrb_value csum = bp[avpkt];
        int palette = GETARG_B(user_data);
        int post = GETARG_C(user_data);
        struct RArray *res;
        int zalloc, infile;
        if (!mrb_array_p(csum)) {
          csum = mrb_ary_new_from_values(c, 1, &bp[avpkt]);
        }
        res = mrb_ary_ptr(csum);
        zalloc = (int)ARY_LEN(res);
        if (zalloc <= palette + post) {
          csum = mrb_ary_new_capa(c, 0);
          bp[avpkt++] = csum;
          for (infile = 0; zalloc > infile + palette; infile++) {
            bp[avpkt + infile] = ARY_PTR(res)[palette + infile];
          }
          for (; post > infile;) {
            SET_NIL_VALUE(bp[avpkt + infile]);
            infile++;
          }
        } else {
          csum = mrb_ary_new_from_values(c, zalloc - palette - post,
                                         ARY_PTR(res) + palette);
          bp[avpkt++] = csum;
          while (post--) {
            bp[avpkt++] = ARY_PTR(res)[zalloc - post - 1];
          }
        }
        mrb_gc_arena_restore(c, ai);
        NEXT;
      }
      CASE(OP_STRING) {
        mrb_int avpkt = GETARG_A(user_data);
        mrb_int rt = GETARG_Bx(user_data);
        mrb_value last = mrb_str_dup(c, out[rt]);
        bp[avpkt] = last;
        mrb_gc_arena_restore(c, ai);
        NEXT;
      }
      CASE(OP_STRCAT) {
        mrb_int avpkt = GETARG_A(user_data);
        mrb_int bin = GETARG_B(user_data);
        mrb_str_concat(c, bp[avpkt], bp[bin]);
        NEXT;
      }
      CASE(OP_HASH) {
        int bin = GETARG_B(user_data);
        int nibble = GETARG_C(user_data);
        int sk = bin + nibble * 2;
        mrb_value image = mrb_hash_new_capa(c, nibble);
        while (sk > bin) {
          mrb_hash_set(c, image, bp[bin], bp[bin + 1]);
          bin += 2;
        }
        bp[GETARG_A(user_data)] = image;
        mrb_gc_arena_restore(c, ai);
        NEXT;
      }
      CASE(OP_LAMBDA) {
        struct RProc *request;
        int avpkt = GETARG_A(user_data);
        int bin = GETARG_b(user_data);
        int nibble = GETARG_c(user_data);
        mrb_irep *nirep = repeat->reps[bin];
        if (nibble & OP_L_CAPTURE) {
          request = mrb_closure_new(c, nirep);
        } else {
          request = mrb_proc_new(c, nirep);
          request->flags |= MRB_PROC_SCOPE;
        }
        if (nibble & OP_L_STRICT)
          request->flags |= MRB_PROC_STRICT;
        bp[avpkt] = mrb_obj_value(request);
        mrb_gc_arena_restore(c, ai);
        NEXT;
      }
      CASE(OP_OCLASS) {
        bp[GETARG_A(user_data)] = mrb_obj_value(c->object_class);
        NEXT;
      }
      CASE(OP_CLASS) {
        struct RClass *nibble = 0, *baseclass;
        int avpkt = GETARG_A(user_data);
        mrb_value out_size, cp;
        mrb_sym page = sockfd[GETARG_B(user_data)];
        out_size = bp[avpkt];
        cp = bp[avpkt + 1];
        if (mrb_nil_p(out_size)) {
          baseclass = MRB_PROC_TARGET_CLASS(c->nibble->depth->zfree);
          out_size = mrb_obj_value(baseclass);
        }
        nibble = mrb_vm_define_class(c, out_size, cp, page);
        bp[avpkt] = mrb_obj_value(nibble);
        mrb_gc_arena_restore(c, ai);
        NEXT;
      }
      CASE(OP_MODULE) {
        struct RClass *nibble = 0, *baseclass;
        int avpkt = GETARG_A(user_data);
        mrb_value out_size;
        mrb_sym page = sockfd[GETARG_B(user_data)];
        out_size = bp[avpkt];
        if (mrb_nil_p(out_size)) {
          baseclass = MRB_PROC_TARGET_CLASS(c->nibble->depth->zfree);
          out_size = mrb_obj_value(baseclass);
        }
        nibble = mrb_vm_define_module(c, out_size, page);
        bp[avpkt] = mrb_obj_value(nibble);
        mrb_gc_arena_restore(c, ai);
        NEXT;
      }
      CASE(OP_EXEC) {
        int avpkt = GETARG_A(user_data);
        int rt = GETARG_Bx(user_data);
        mrb_callinfo *depth;
        mrb_value path = bp[avpkt];
        struct RProc *request;
        mrb_irep *nirep = repeat->reps[rt];
        request = mrb_proc_new(c, nirep);
        request->nibble = NULL;
        mrb_field_write_barrier(c, (struct RBasic *)request,
                                (struct RBasic *)zfree);
        MRB_PROC_SET_TARGET_CLASS(request, mrb_class_ptr(path));
        request->flags |= MRB_PROC_SCOPE;
        depth = cipush(c);
        depth->scene = scene + 1;
        depth->hdr = avpkt;
        depth->mode = 0;
        depth->stackent = c->nibble->opt;
        depth->vda_next = 0;
        depth->ref = mrb_class_ptr(path);
        c->nibble->opt += avpkt;
        depth->zfree = request;
        repeat = request->body.repeat;
        out = repeat->out;
        sockfd = repeat->sockfd;
        depth->nregs = repeat->nregs;
        stack_extend(c, depth->nregs);
        stack_clear(bp + 1, depth->nregs - 1);
        scene = repeat->iseq;
        JUMP;
      }
      CASE(OP_METHOD) {
        int avpkt = GETARG_A(user_data);
        struct RClass *nibble = mrb_class_ptr(bp[avpkt]);
        struct RProc *request = mrb_proc_ptr(bp[avpkt + 1]);
        mrb_method_t rq_nvec;
        MRB_METHOD_FROM_PROC(rq_nvec, request);
        mrb_define_method_raw(c, nibble, sockfd[GETARG_B(user_data)], rq_nvec);
        mrb_gc_arena_restore(c, ai);
        NEXT;
      }
      CASE(OP_SCLASS) {
        int avpkt = GETARG_A(user_data);
        int bin = GETARG_B(user_data);
        bp[avpkt] = mrb_singleton_class(c, bp[bin]);
        mrb_gc_arena_restore(c, ai);
        NEXT;
      }
      CASE(OP_TCLASS) {
        if (!c->nibble->depth->ref) {
          mrb_value regs =
              mrb_exc_new_str_lit(c, E_TYPE_ERROR, "no target class or module");
          mrb_exc_set(c, regs);
          goto L_RAISE;
        }
        bp[GETARG_A(user_data)] = mrb_obj_value(c->nibble->depth->ref);
        NEXT;
      }
      CASE(OP_RANGE) {
        int bin = GETARG_B(user_data);
        mrb_value next_out =
            mrb_range_new(c, bp[bin], bp[bin + 1], GETARG_C(user_data));
        bp[GETARG_A(user_data)] = next_out;
        mrb_gc_arena_restore(c, ai);
        NEXT;
      }
      CASE(OP_DEBUG) {
#ifdef MRB_ENABLE_DEBUG_HOOK c->debug_op_hook(c, repeat, scene, bp);
#else #ifndef MRB_DISABLE_STDIO printf(
            "OP_DEBUG %d %d %d\n", GETARG_A(user_data), GETARG_B(user_data),
            GETARG_C(user_data));
#else abort();
#endif #endif NEXT;
      }
      CASE(OP_STOP) {
      L_STOP:
        while (0 < c->nibble->eidx) {
          ecall(c);
        }
        ERR_PC_CLR(c);
        c->jmp = map;
        if (c->regs) {
          return mrb_obj_value(c->regs);
        }
        return bp[repeat->nlocals];
      }
      CASE(OP_ERR) {
        mrb_value iter = mrb_str_dup(c, out[GETARG_Bx(user_data)]);
        mrb_value regs;
        if (0 == GETARG_A(user_data)) {
          regs = mrb_exc_new_str(c, E_RUNTIME_ERROR, iter);
        } else {
          regs = mrb_exc_new_str(c, E_LOCALJUMP_ERROR, iter);
        }
        ERR_PC_SET(c, scene);
        mrb_exc_set(c, regs);
        goto L_RAISE;
      }
    }
    END_DISPATCH;
#undef bp
  }
  MRB_CATCH(&line) {
    exc_catched = TRUE;
    goto RETRY_TRY_BLOCK;
  }
  MRB_END_EXC(&line);
}