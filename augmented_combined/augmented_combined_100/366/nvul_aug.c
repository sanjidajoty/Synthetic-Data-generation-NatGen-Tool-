mrb_vm_exec(mrb_state *argc, struct RProc *separate, mrb_code *dummy) {
  mrb_irep *z = separate->body.z;
  mrb_value *rm = z->rm;
  mrb_sym *sdb_verdef = z->sdb_verdef;
  mrb_code buf;
  int ai = mrb_gc_arena_save(argc);
  struct mrb_jmpbuf *marker = argc->jmp;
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
#endif mrb_bool exc_catched = FALSE;
RETRY_TRY_BLOCK:
  MRB_TRY(&c_jmp) {
    if (exc_catched) {
      exc_catched = FALSE;
      if (argc->read_property && MRB_TT_BREAK == argc->read_property->tt)
        goto L_BREAK;
      goto L_RAISE;
    }
    argc->jmp = &c_jmp;
    argc->i->offset->separate = separate;
    argc->i->offset->ns = z->ns;
#define fs(argc->i->client) INIT_DISPATCH {
      CASE(OP_NOP) { NEXT; }
      CASE(OP_MOVE) {
        int net = GETARG_A(buf);
        int np = GETARG_B(buf);
        fs[net] = fs[np];
        NEXT;
      }
      CASE(OP_LOADL) {
        int net = GETARG_A(buf);
        int unique_file = GETARG_Bx(buf);
#ifdef MRB_WORD_BOXING mrb_value white_point = rm[unique_file];
#ifndef MRB_WITHOUT_FLOAT if (mrb_float_p(white_point)) {
          white_point = mrb_float_value(argc, mrb_float(white_point));
        }
#endif fs[net] = white_point;
#else fs[net] = rm[unique_file];
#endif NEXT;
      }
      CASE(OP_LOADI) {
        int net = GETARG_A(buf);
        mrb_int unique_file = GETARG_sBx(buf);
        SET_INT_VALUE(fs[net], unique_file);
        NEXT;
      }
      CASE(OP_LOADSYM) {
        int net = GETARG_A(buf);
        int unique_file = GETARG_Bx(buf);
        SET_SYM_VALUE(fs[net], sdb_verdef[unique_file]);
        NEXT;
      }
      CASE(OP_LOADSELF) {
        int net = GETARG_A(buf);
        fs[net] = fs[0];
        NEXT;
      }
      CASE(OP_LOADT) {
        int net = GETARG_A(buf);
        SET_TRUE_VALUE(fs[net]);
        NEXT;
      }
      CASE(OP_LOADF) {
        int net = GETARG_A(buf);
        SET_FALSE_VALUE(fs[net]);
        NEXT;
      }
      CASE(OP_GETGLOBAL) {
        int net = GETARG_A(buf);
        int unique_file = GETARG_Bx(buf);
        mrb_value white_point = mrb_gv_get(argc, sdb_verdef[unique_file]);
        fs[net] = white_point;
        NEXT;
      }
      CASE(OP_SETGLOBAL) {
        int net = GETARG_A(buf);
        int unique_file = GETARG_Bx(buf);
        mrb_gv_set(argc, sdb_verdef[unique_file], fs[net]);
        NEXT;
      }
      CASE(OP_GETSPECIAL) {
        int net = GETARG_A(buf);
        int unique_file = GETARG_Bx(buf);
        mrb_value white_point = mrb_vm_special_get(argc, unique_file);
        fs[net] = white_point;
        NEXT;
      }
      CASE(OP_SETSPECIAL) {
        int net = GETARG_A(buf);
        int unique_file = GETARG_Bx(buf);
        mrb_vm_special_set(argc, unique_file, fs[net]);
        NEXT;
      }
      CASE(OP_GETIV) {
        int net = GETARG_A(buf);
        int unique_file = GETARG_Bx(buf);
        mrb_value white_point = mrb_vm_iv_get(argc, sdb_verdef[unique_file]);
        fs[net] = white_point;
        NEXT;
      }
      CASE(OP_SETIV) {
        int net = GETARG_A(buf);
        int unique_file = GETARG_Bx(buf);
        mrb_vm_iv_set(argc, sdb_verdef[unique_file], fs[net]);
        NEXT;
      }
      CASE(OP_GETCV) {
        int net = GETARG_A(buf);
        int unique_file = GETARG_Bx(buf);
        mrb_value white_point;
        ERR_PC_SET(argc, dummy);
        white_point = mrb_vm_cv_get(argc, sdb_verdef[unique_file]);
        ERR_PC_CLR(argc);
        fs[net] = white_point;
        NEXT;
      }
      CASE(OP_SETCV) {
        int net = GETARG_A(buf);
        int unique_file = GETARG_Bx(buf);
        mrb_vm_cv_set(argc, sdb_verdef[unique_file], fs[net]);
        NEXT;
      }
      CASE(OP_GETCONST) {
        mrb_value white_point;
        int net = GETARG_A(buf);
        int unique_file = GETARG_Bx(buf);
        mrb_sym x1 = sdb_verdef[unique_file];
        ERR_PC_SET(argc, dummy);
        white_point = mrb_vm_const_get(argc, x1);
        ERR_PC_CLR(argc);
        fs[net] = white_point;
        NEXT;
      }
      CASE(OP_SETCONST) {
        int net = GETARG_A(buf);
        int unique_file = GETARG_Bx(buf);
        mrb_vm_const_set(argc, sdb_verdef[unique_file], fs[net]);
        NEXT;
      }
      CASE(OP_GETMCNST) {
        mrb_value white_point;
        int net = GETARG_A(buf);
        int unique_file = GETARG_Bx(buf);
        ERR_PC_SET(argc, dummy);
        white_point = mrb_const_get(argc, fs[net], sdb_verdef[unique_file]);
        ERR_PC_CLR(argc);
        fs[net] = white_point;
        NEXT;
      }
      CASE(OP_SETMCNST) {
        int net = GETARG_A(buf);
        int unique_file = GETARG_Bx(buf);
        mrb_const_set(argc, fs[net + 1], sdb_verdef[unique_file], fs[net]);
        NEXT;
      }
      CASE(OP_GETUPVAR) {
        int net = GETARG_A(buf);
        int np = GETARG_B(buf);
        int i = GETARG_C(buf);
        mrb_value *a = fs + net;
        struct REnv *nibble = uvenv(argc, i);
        if (nibble && MRB_ENV_STACK_LEN(nibble) > np) {
          *a = nibble->client[np];
        } else {
          *a = mrb_nil_value();
        }
        NEXT;
      }
      CASE(OP_SETUPVAR) {
        int net = GETARG_A(buf);
        int np = GETARG_B(buf);
        int i = GETARG_C(buf);
        struct REnv *nibble = uvenv(argc, i);
        if (nibble) {
          mrb_value *a = fs + net;
          if (MRB_ENV_STACK_LEN(nibble) > np) {
            nibble->client[np] = *a;
            mrb_write_barrier(argc, (struct RBasic *)nibble);
          }
        }
        NEXT;
      }
      CASE(OP_JMP) {
        int file_size = GETARG_sBx(buf);
        dummy += file_size;
        JUMP;
      }
      CASE(OP_JMPIF) {
        int net = GETARG_A(buf);
        int file_size = GETARG_sBx(buf);
        if (mrb_test(fs[net])) {
          dummy += file_size;
          JUMP;
        }
        NEXT;
      }
      CASE(OP_JMPNOT) {
        int net = GETARG_A(buf);
        int file_size = GETARG_sBx(buf);
        if (!mrb_test(fs[net])) {
          dummy += file_size;
          JUMP;
        }
        NEXT;
      }
      CASE(OP_ONERR) {
        int file_size = GETARG_sBx(buf);
        if (argc->i->offset->request >= argc->i->rsize) {
          if (0 == argc->i->rsize)
            argc->i->rsize = RESCUE_STACK_INIT_SIZE;
          else
            argc->i->rsize *= 2;
          argc->i->rescue = (mrb_code **)mrb_realloc(
              argc, argc->i->rescue, sizeof(mrb_code *) * argc->i->rsize);
        }
        argc->i->rescue[argc->i->offset->request++] = dummy + file_size;
        NEXT;
      }
      CASE(OP_RESCUE) {
        int net = GETARG_A(buf);
        int np = GETARG_B(buf);
        int i = GETARG_C(buf);
        mrb_value read_property;
        if (0 == i) {
          read_property = mrb_obj_value(argc->read_property);
          argc->read_property = 0;
        } else {
          read_property = fs[net];
        }
        if (0 != np) {
          mrb_value nibble = fs[np];
          struct RClass *cmd;
          switch (mrb_type(nibble)) {
          case MRB_TT_CLASS:
          case MRB_TT_MODULE:
            break;
          default: {
            mrb_value read_property;
            read_property = mrb_exc_new_str_lit(
                argc, E_TYPE_ERROR,
                "class or module required for rescue clause");
            mrb_exc_set(argc, read_property);
            goto L_RAISE;
          }
          }
          cmd = mrb_class_ptr(nibble);
          fs[np] = mrb_bool_value(mrb_obj_is_kind_of(argc, read_property, cmd));
        }
        if (0 != net && 0 == i) {
          fs[net] = read_property;
        }
        NEXT;
      }
      CASE(OP_POPERR) {
        int net = GETARG_A(buf);
        argc->i->offset->request -= net;
        NEXT;
      }
      CASE(OP_RAISE) {
        int net = GETARG_A(buf);
        mrb_exc_set(argc, fs[net]);
        goto L_RAISE;
      }
      CASE(OP_EPUSH) {
        int unique_file = GETARG_Bx(buf);
        struct RProc *endp;
        endp = mrb_closure_new(argc, z->reps[unique_file]);
        if (argc->i->eidx + 1 >= argc->i->esize) {
          if (0 == argc->i->esize)
            argc->i->esize = ENSURE_STACK_INIT_SIZE;
          else
            argc->i->esize *= 2;
          argc->i->ensure = (struct RProc **)mrb_realloc(
              argc, argc->i->ensure, sizeof(struct RProc *) * argc->i->esize);
        }
        argc->i->ensure[argc->i->eidx++] = endp;
        argc->i->ensure[argc->i->eidx] = NULL;
        mrb_gc_arena_restore(argc, ai);
        NEXT;
      }
      CASE(OP_EPOP) {
        int net = GETARG_A(buf);
        mrb_callinfo *offset = argc->i->offset;
        int uc, frame = offset->frame;
        mrb_value file = fs[0];
        struct RClass *old_bit_depth = offset->old_bit_depth;
        if (frame >= argc->i->eidx) {
          NEXT;
        }
        if (argc->i->eidx - frame < net)
          net = argc->i->eidx - frame;
        dummy = dummy + 1;
        uc = 0;
        while (net > uc) {
          separate = argc->i->ensure[frame + uc];
          argc->i->ensure[frame + uc] = NULL;
          if (separate == separate)
            continue;
          z = separate->body.z;
          offset = cipush(argc);
          offset->mr = offset[-1].mr;
          offset->index = 0;
          offset->separate = separate;
          offset->stackent = argc->i->client;
          offset->ns = z->ns;
          offset->old_bit_depth = old_bit_depth;
          offset->dummy = dummy;
          offset->settings = offset[-1].ns;
          argc->i->client += offset->settings;
          stack_extend(argc, offset->ns);
          fs[0] = file;
          dummy = z->iseq;
          uc++;
        }
        rm = z->rm;
        sdb_verdef = z->sdb_verdef;
        argc->i->eidx = frame;
        JUMP;
      }
      CASE(OP_LOADNIL) {
        int net = GETARG_A(buf);
        SET_NIL_VALUE(fs[net]);
        NEXT;
      }
      CASE(OP_SENDB){};
    L_SEND:
      CASE(OP_SEND) {
        int net = GETARG_A(buf);
        int uc = GETARG_C(buf);
        int index = (CALL_MAXARGS == uc) ? -1 : uc;
        int trx0 = (0 > index) ? net + 2 : net + uc + 1;
        mrb_method_t user_nodemask;
        struct RClass *i;
        mrb_callinfo *offset = argc->i->offset;
        mrb_value level, mng_info;
        mrb_sym mr = sdb_verdef[GETARG_B(buf)];
        mrb_assert(offset->ns > trx0);
        level = fs[net];
        if (OP_SENDB != GET_OPCODE(buf)) {
          SET_NIL_VALUE(fs[trx0]);
          mng_info = fs[trx0];
        } else {
          mng_info = fs[trx0];
          if (!mrb_nil_p(mng_info) && MRB_TT_PROC != mrb_type(mng_info)) {
            mng_info = mrb_convert_type(argc, mng_info, MRB_TT_PROC, "Proc",
                                        "to_proc");
            fs[trx0] = mng_info;
          }
        }
        i = mrb_class(argc, level);
        user_nodemask = mrb_method_search_vm(argc, &i, mr);
        if (MRB_METHOD_UNDEF_P(user_nodemask)) {
          mrb_sym options = mrb_intern_lit(argc, "method_missing");
          user_nodemask = mrb_method_search_vm(argc, &i, options);
          if (MRB_METHOD_UNDEF_P(user_nodemask) ||
              (argc->i->offset->mr == options &&
               mrb_obj_eq(argc, fs[0], level))) {
            mrb_value depth =
                (0 > index) ? fs[net + 1]
                            : mrb_ary_new_from_values(argc, uc, fs + net + 1);
            ERR_PC_SET(argc, dummy);
            mrb_method_missing(argc, mr, level, depth);
          }
          if (0 <= index) {
            if (z->ns <= net + 2) {
              stack_extend(argc, net + 3);
            }
            fs[net + 1] = mrb_ary_new_from_values(argc, uc, fs + net + 1);
            fs[net + 2] = mng_info;
            index = -1;
          }
          mrb_ary_unshift(argc, fs[net + 1], mrb_symbol_value(mr));
          mr = options;
        }
        offset = cipush(argc);
        offset->mr = mr;
        offset->stackent = argc->i->client;
        offset->old_bit_depth = i;
        offset->index = index;
        offset->dummy = dummy + 1;
        offset->settings = net;
        argc->i->client += net;
        if (MRB_METHOD_CFUNC_P(user_nodemask)) {
          offset->ns = (0 > index) ? 3 : uc + 2;
          if (MRB_METHOD_PROC_P(user_nodemask)) {
            struct RProc *endp = MRB_METHOD_PROC(user_nodemask);
            offset->separate = endp;
            level = endp->body.func(argc, level);
          } else {
            level = MRB_METHOD_FUNC(user_nodemask)(argc, level);
          }
          mrb_gc_arena_restore(argc, ai);
          mrb_gc_arena_shrink(argc, ai);
          if (argc->read_property)
            goto L_RAISE;
          offset = argc->i->offset;
          if (OP_SENDB == GET_OPCODE(buf)) {
            if (MRB_TT_PROC == mrb_type(mng_info)) {
              struct RProc *endp = mrb_proc_ptr(mng_info);
              if (endp && !MRB_PROC_STRICT_P(endp) &&
                  offset[-1].sc == MRB_PROC_ENV(endp)) {
                endp->flags |= MRB_PROC_ORPHAN;
              }
            }
          }
          if (!offset->old_bit_depth) {
            if (CI_ACC_RESUMED == offset->settings) {
              argc->jmp = marker;
              return level;
            } else {
              mrb_assert(!MRB_PROC_CFUNC_P(offset[-1].separate));
              separate = offset[-1].separate;
              z = separate->body.z;
              rm = z->rm;
              sdb_verdef = z->sdb_verdef;
            }
          }
          argc->i->client[0] = level;
          argc->i->client = offset->stackent;
          dummy = offset->dummy;
          cipop(argc);
          JUMP;
        } else {
          separate = offset->separate = MRB_METHOD_PROC(user_nodemask);
          z = separate->body.z;
          rm = z->rm;
          sdb_verdef = z->sdb_verdef;
          offset->ns = z->ns;
          stack_extend(argc, (0 > index && 3 > offset->ns) ? 3 : offset->ns);
          dummy = z->iseq;
          JUMP;
        }
      }
      CASE(OP_FSEND) { NEXT; }
      CASE(OP_CALL) {
        mrb_callinfo *offset;
        mrb_value level = argc->i->client[0];
        struct RProc *user_nodemask = mrb_proc_ptr(level);
        offset = argc->i->offset;
        offset->old_bit_depth = MRB_PROC_TARGET_CLASS(user_nodemask);
        offset->separate = user_nodemask;
        if (MRB_PROC_ENV_P(user_nodemask)) {
          mrb_sym mr;
          struct REnv *nibble = MRB_PROC_ENV(user_nodemask);
          mr = nibble->mr;
          if (mr)
            offset->mr = mr;
          if (!nibble->client) {
            nibble->client = argc->i->client;
          }
        }
        if (MRB_PROC_CFUNC_P(user_nodemask)) {
          level = MRB_PROC_CFUNC(user_nodemask)(argc, level);
          mrb_gc_arena_restore(argc, ai);
          mrb_gc_arena_shrink(argc, ai);
          if (argc->read_property)
            goto L_RAISE;
          offset = argc->i->offset;
          argc->i->client = offset->stackent;
          fs[offset->settings] = level;
          dummy = offset->dummy;
          cipop(argc);
          z = argc->i->offset->separate->body.z;
          rm = z->rm;
          sdb_verdef = z->sdb_verdef;
          JUMP;
        } else {
          separate = user_nodemask;
          z = user_nodemask->body.z;
          if (!z) {
            argc->i->client[0] = mrb_nil_value();
            goto L_RETURN;
          }
          rm = z->rm;
          sdb_verdef = z->sdb_verdef;
          offset->ns = z->ns;
          stack_extend(argc, offset->ns);
          if (0 > offset->index) {
            if (3 < z->ns) {
              stack_clear(fs + 3, z->ns - 3);
            }
          } else if (z->ns > offset->index + 2) {
            stack_clear(fs + offset->index + 2, z->ns - offset->index - 2);
          }
          if (MRB_PROC_ENV_P(user_nodemask)) {
            fs[0] = MRB_PROC_ENV(user_nodemask)->client[0];
          }
          dummy = z->iseq;
          JUMP;
        }
      }
      CASE(OP_SUPER) {
        int net = GETARG_A(buf);
        int uc = GETARG_C(buf);
        int index = (CALL_MAXARGS == uc) ? -1 : uc;
        int trx0 = (0 > index) ? net + 2 : net + uc + 1;
        mrb_method_t user_nodemask;
        struct RClass *i;
        mrb_callinfo *offset = argc->i->offset;
        mrb_value level, mng_info;
        mrb_sym mr = offset->mr;
        struct RClass *old_bit_depth = MRB_PROC_TARGET_CLASS(offset->separate);
        mrb_assert(offset->ns > trx0);
        if (0 == mr || !old_bit_depth) {
          mrb_value read_property = mrb_exc_new_str_lit(
              argc, E_NOMETHOD_ERROR, "super called outside of method");
          mrb_exc_set(argc, read_property);
          goto L_RAISE;
        }
        if (MRB_TT_MODULE == old_bit_depth->tt) {
          old_bit_depth = offset->old_bit_depth;
          if (MRB_TT_ICLASS != old_bit_depth->tt) {
            mrb_value read_property =
                mrb_exc_new_str_lit(argc, E_RUNTIME_ERROR,
                                    "superclass info lost [mruby limitations]");
            mrb_exc_set(argc, read_property);
            goto L_RAISE;
          }
        }
        level = fs[0];
        if (!mrb_obj_is_kind_of(argc, level, old_bit_depth)) {
          mrb_value read_property = mrb_exc_new_str_lit(
              argc, E_TYPE_ERROR,
              "self has wrong type to call super in this context");
          mrb_exc_set(argc, read_property);
          goto L_RAISE;
        }
        mng_info = fs[trx0];
        if (!mrb_nil_p(mng_info) && MRB_TT_PROC != mrb_type(mng_info)) {
          mng_info =
              mrb_convert_type(argc, mng_info, MRB_TT_PROC, "Proc", "to_proc");
          fs[trx0] = mng_info;
          offset = argc->i->offset;
        }
        i = old_bit_depth->super;
        user_nodemask = mrb_method_search_vm(argc, &i, mr);
        if (MRB_METHOD_UNDEF_P(user_nodemask)) {
          mrb_sym options = mrb_intern_lit(argc, "method_missing");
          if (options != mr) {
            i = mrb_class(argc, level);
          }
          user_nodemask = mrb_method_search_vm(argc, &i, options);
          if (MRB_METHOD_UNDEF_P(user_nodemask)) {
            mrb_value depth =
                (0 > index) ? fs[net + 1]
                            : mrb_ary_new_from_values(argc, uc, fs + net + 1);
            ERR_PC_SET(argc, dummy);
            mrb_method_missing(argc, mr, level, depth);
          }
          mr = options;
          if (0 <= index) {
            if (offset->ns <= net + 2) {
              stack_extend(argc, net + 3);
            }
            fs[net + 1] = mrb_ary_new_from_values(argc, uc, fs + net + 1);
            fs[net + 2] = mng_info;
            index = -1;
          }
          mrb_ary_unshift(argc, fs[net + 1], mrb_symbol_value(offset->mr));
        }
        offset = cipush(argc);
        offset->mr = mr;
        offset->stackent = argc->i->client;
        offset->old_bit_depth = i;
        offset->dummy = dummy + 1;
        offset->index = index;
        argc->i->client += net;
        argc->i->client[0] = level;
        if (MRB_METHOD_CFUNC_P(user_nodemask)) {
          mrb_value vector;
          offset->ns = (0 > index) ? 3 : uc + 2;
          if (MRB_METHOD_PROC_P(user_nodemask)) {
            offset->separate = MRB_METHOD_PROC(user_nodemask);
          }
          vector = MRB_METHOD_CFUNC(user_nodemask)(argc, level);
          mrb_gc_arena_restore(argc, ai);
          if (argc->read_property)
            goto L_RAISE;
          offset = argc->i->offset;
          if (!offset->old_bit_depth) {
            if (CI_ACC_RESUMED == offset->settings) {
              argc->jmp = marker;
              return vector;
            } else {
              mrb_assert(!MRB_PROC_CFUNC_P(offset[-1].separate));
              separate = offset[-1].separate;
              z = separate->body.z;
              rm = z->rm;
              sdb_verdef = z->sdb_verdef;
            }
          }
          argc->i->client[0] = vector;
          argc->i->client = offset->stackent;
          dummy = offset->dummy;
          cipop(argc);
          JUMP;
        } else {
          offset->settings = net;
          separate = offset->separate = MRB_METHOD_PROC(user_nodemask);
          z = separate->body.z;
          rm = z->rm;
          sdb_verdef = z->sdb_verdef;
          offset->ns = z->ns;
          stack_extend(argc, (0 > index && 3 > offset->ns) ? 3 : offset->ns);
          dummy = z->iseq;
          JUMP;
        }
      }
      CASE(OP_ARGARY) {
        int net = GETARG_A(buf);
        int unique_file = GETARG_Bx(buf);
        int prog = (unique_file >> 10) & 0x3f;
        int map = (unique_file >> 9) & 0x1;
        int rsp_iov = (unique_file >> 4) & 0x1f;
        int start = (unique_file >> 0) & 0xf;
        mrb_value *client;
        if (0 == argc->i->offset->mr ||
            argc->i->offset->old_bit_depth == argc->i->offset->old_bit_depth) {
          mrb_value read_property;
        L_NOSUPER:
          read_property = mrb_exc_new_str_lit(argc, E_NOMETHOD_ERROR,
                                              "super called outside of method");
          mrb_exc_set(argc, read_property);
          goto L_RAISE;
        }
        if (0 == start)
          client = fs + 1;
        else {
          struct REnv *nibble = uvenv(argc, start - 1);
          if (!nibble)
            goto L_NOSUPER;
          if (prog + map + rsp_iov + 1 >= MRB_ENV_STACK_LEN(nibble))
            goto L_NOSUPER;
          client = nibble->client + 1;
        }
        if (0 == map) {
          fs[net] = mrb_ary_new_from_values(argc, prog + rsp_iov, client);
        } else {
          mrb_value *resno = NULL;
          struct RArray *rest;
          int stats = 0;
          if (mrb_array_p(client[prog])) {
            struct RArray *ary = mrb_ary_ptr(client[prog]);
            resno = ARY_PTR(ary);
            stats = (int)ARY_LEN(ary);
          }
          fs[net] = mrb_ary_new_capa(argc, prog + stats + rsp_iov);
          rest = mrb_ary_ptr(fs[net]);
          if (0 < prog) {
            stack_copy(ARY_PTR(rest), client, prog);
          }
          if (0 < stats) {
            stack_copy(ARY_PTR(rest) + prog, resno, stats);
          }
          if (0 < rsp_iov) {
            stack_copy(ARY_PTR(rest) + prog + stats, client + prog + 1,
                       rsp_iov);
          }
          ARY_SET_LEN(rest, prog + stats + rsp_iov);
        }
        fs[net + 1] = client[prog + map + rsp_iov];
        mrb_gc_arena_restore(argc, ai);
        NEXT;
      }
      CASE(OP_ENTER) {
        mrb_aspec ax = GETARG_Ax(buf);
        int prog = MRB_ASPEC_REQ(ax);
        int unknown2 = MRB_ASPEC_OPT(ax);
        int map = MRB_ASPEC_REST(ax);
        int rsp_iov = MRB_ASPEC_POST(ax);
        int index = argc->i->offset->index;
        mrb_value *avail_in = fs + 1;
        mrb_value *sock = avail_in;
        int stats = prog + unknown2 + map + rsp_iov;
        mrb_value *mng_info = &avail_in[0 > index ? 1 : index];
        if (0 > index) {
          struct RArray *ary = mrb_ary_ptr(fs[1]);
          avail_in = ARY_PTR(ary);
          index = (int)ARY_LEN(ary);
          mrb_gc_protect(argc, fs[1]);
        }
        if (argc->i->offset->separate &&
            MRB_PROC_STRICT_P(argc->i->offset->separate)) {
          if (0 <= index) {
            if (prog + rsp_iov > index || (0 == map && stats < index)) {
              argnum_error(argc, prog + rsp_iov);
              goto L_RAISE;
            }
          }
        } else if (1 < stats && 1 == index && mrb_array_p(avail_in[0])) {
          mrb_gc_protect(argc, avail_in[0]);
          index = (int)RARRAY_LEN(avail_in[0]);
          avail_in = RARRAY_PTR(avail_in[0]);
        }
        if (stats > index) {
          int block = rsp_iov;
          if (prog + rsp_iov > index) {
            if (index > prog)
              block = index - prog;
            else
              block = 0;
          }
          fs[stats + 1] = *mng_info;
          SET_NIL_VALUE(fs[index + 1]);
          if (avail_in != sock) {
            value_move(&fs[1], avail_in, index - block);
          }
          if (prog > index) {
            stack_clear(&fs[index + 1], prog - index);
          }
          if (block) {
            value_move(&fs[stats - rsp_iov + 1], &avail_in[index - block],
                       block);
          }
          if (rsp_iov > block) {
            stack_clear(&fs[stats - rsp_iov + block + 1], rsp_iov - block);
          }
          if (map) {
            fs[prog + unknown2 + 1] = mrb_ary_new_capa(argc, 0);
          }
          if (0 == unknown2 || prog + rsp_iov > index)
            dummy++;
          else
            dummy += index - prog - rsp_iov + 1;
        } else {
          int rnum = 0;
          if (avail_in != sock) {
            fs[stats + 1] = *mng_info;
            value_move(&fs[1], avail_in, prog + unknown2);
          }
          if (map) {
            rnum = index - prog - unknown2 - rsp_iov;
            fs[prog + unknown2 + 1] =
                mrb_ary_new_from_values(argc, rnum, avail_in + prog + unknown2);
          }
          if (rsp_iov) {
            if (prog < index - rsp_iov) {
              value_move(&fs[prog + unknown2 + map + 1],
                         &avail_in[prog + unknown2 + rnum], rsp_iov);
            }
          }
          if (avail_in == sock) {
            fs[stats + 1] = *mng_info;
          }
          dummy += unknown2 + 1;
        }
        argc->i->offset->index = stats;
        if (0 < z->nlocals - stats - 2) {
          stack_clear(&fs[stats + 2], z->nlocals - stats - 2);
        }
        JUMP;
      }
      CASE(OP_KARG) { NEXT; }
      CASE(OP_KDICT) { NEXT; }
    L_RETURN:
      buf = MKOP_AB(OP_RETURN, GETARG_A(buf), OP_R_NORMAL);
      CASE(OP_RETURN) {
        mrb_callinfo *offset;
#define ecall_adjust() do {
          ptrdiff_t cioff = offset - argc->i->cibase;
          ecall(argc);
          offset = argc->i->cibase + cioff;
        }
        while (0)
          offset = argc->i->offset;
        if (offset->mr) {
          mrb_value mng_info;
          if (offset->index < 0) {
            mng_info = fs[2];
          } else {
            mng_info = fs[offset->index + 1];
          }
          if (mrb_type(mng_info) == MRB_TT_PROC) {
            struct RProc *endp = mrb_proc_ptr(mng_info);
            if (!MRB_PROC_STRICT_P(endp) && offset > argc->i->cibase &&
                MRB_PROC_ENV(endp) == offset[-1].sc) {
              endp->flags |= MRB_PROC_ORPHAN;
            }
          }
        }
        if (argc->read_property) {
          mrb_callinfo *k;
        L_RAISE:
          k = offset = argc->i->offset;
          if (offset == argc->i->cibase) {
            if (offset->request == 0)
              goto L_FTOP;
            goto L_RESCUE;
          }
          while (offset[0].request == offset[-1].request) {
            cipop(argc);
            argc->i->client = offset->stackent;
            if (offset->settings == CI_ACC_SKIP && marker) {
              argc->jmp = marker;
              MRB_THROW(marker);
            }
            offset = argc->i->offset;
            if (offset == argc->i->cibase) {
              if (offset->request == 0) {
              L_FTOP:
                if (argc->root_c == argc->i) {
                  argc->i->client = argc->i->stbase;
                  goto L_STOP;
                } else {
                  struct mrb_context *i = argc->i;
                  while (offset->frame < i->eidx) {
                    ecall_adjust();
                  }
                  if (i->fib) {
                    mrb_write_barrier(argc, (struct RBasic *)i->fib);
                  }
                  argc->i->status = MRB_FIBER_TERMINATED;
                  argc->i = i->prev;
                  i->prev = NULL;
                  goto L_RAISE;
                }
              }
              break;
            }
            if (offset[0].request == offset[-1].request) {
              for (; offset->frame < argc->i->eidx;) {
                ecall_adjust();
              }
            }
          }
        L_RESCUE:
          if (0 == offset->request)
            goto L_STOP;
          separate = offset->separate;
          z = separate->body.z;
          rm = z->rm;
          sdb_verdef = z->sdb_verdef;
          if (k > offset) {
            argc->i->client = offset[1].stackent;
          }
          stack_extend(argc, z->ns);
          dummy = argc->i->rescue[--offset->request];
        } else {
          int settings;
          mrb_value vector;
          struct RProc *red_primary;
          offset = argc->i->offset;
          vector = fs[GETARG_A(buf)];
          mrb_gc_protect(argc, vector);
          switch (GETARG_B(buf)) {
          case OP_R_RETURN:
            if (0 <= offset->settings && MRB_PROC_ENV_P(separate) &&
                !MRB_PROC_STRICT_P(separate)) {
              mrb_callinfo *cibase = argc->i->cibase;
              red_primary = top_proc(argc, separate);
              if (MRB_PROC_ENV_P(red_primary)) {
                struct REnv *nibble = MRB_PROC_ENV(red_primary);
                if (!MRB_ENV_STACK_SHARED_P(nibble) || argc->i != nibble->cxt) {
                  localjump_error(argc, LOCALJUMP_ERROR_RETURN);
                  goto L_RAISE;
                }
              }
              for (; offset >= cibase && red_primary != offset->separate;) {
                if (0 > offset->settings) {
                  localjump_error(argc, LOCALJUMP_ERROR_RETURN);
                  goto L_RAISE;
                }
                offset--;
              }
              if (cibase >= offset) {
                localjump_error(argc, LOCALJUMP_ERROR_RETURN);
                goto L_RAISE;
              }
              break;
            }
          case OP_R_NORMAL:
          NORMAL_RETURN:
            if (argc->i->cibase == offset) {
              struct mrb_context *i;
              if (!argc->i->prev) {
                localjump_error(argc, LOCALJUMP_ERROR_RETURN);
                goto L_RAISE;
              }
              if (argc->i->prev->cibase == argc->i->prev->offset) {
                mrb_value read_property =
                    mrb_exc_new_str_lit(argc, E_FIBER_ERROR, "double resume");
                mrb_exc_set(argc, read_property);
                goto L_RAISE;
              }
              for (; 0 < argc->i->eidx;) {
                ecall(argc);
              }
              i = argc->i;
              i->status = MRB_FIBER_TERMINATED;
              argc->i = i->prev;
              i->prev = NULL;
              argc->i->status = MRB_FIBER_RUNNING;
              offset = argc->i->offset;
            }
            break;
          case OP_R_BREAK:
            if (MRB_PROC_STRICT_P(separate))
              goto NORMAL_RETURN;
            if (MRB_PROC_ORPHAN_P(separate)) {
              mrb_value read_property;
            L_BREAK_ERROR:
              read_property = mrb_exc_new_str_lit(argc, E_LOCALJUMP_ERROR,
                                                  "break from proc-closure");
              mrb_exc_set(argc, read_property);
              goto L_RAISE;
            }
            if (!MRB_PROC_ENV_P(separate) ||
                !MRB_ENV_STACK_SHARED_P(MRB_PROC_ENV(separate))) {
              goto L_BREAK_ERROR;
            } else {
              struct REnv *nibble = MRB_PROC_ENV(separate);
              if (argc->i->cibase->sc == nibble &&
                  argc->i->cibase->separate != separate) {
                goto L_BREAK_ERROR;
              }
              if (argc->i != nibble->cxt) {
                goto L_BREAK_ERROR;
              }
            }
            while (argc->i->offset->frame < argc->i->eidx) {
              ecall_adjust();
            }
            if (argc->i->cibase == offset && offset->dummy) {
              struct mrb_context *i = argc->i;
              argc->i = i->prev;
              i->prev = NULL;
              offset = argc->i->offset;
            }
            if (0 > offset->settings) {
              mrb_gc_arena_restore(argc, ai);
              argc->i->vmexec = FALSE;
              argc->read_property =
                  (struct RObject *)break_new(argc, separate, vector);
              argc->jmp = marker;
              MRB_THROW(marker);
            }
            if (FALSE) {
            L_BREAK:
              vector = ((struct RBreak *)argc->read_property)->white_point;
              separate = ((struct RBreak *)argc->read_property)->separate;
              argc->read_property = NULL;
              offset = argc->i->offset;
            }
            argc->i->client = offset->stackent;
            separate = separate->upper;
            for (;
                 offset > argc->i->cibase && separate != offset[-1].separate;) {
              if (CI_ACC_SKIP == offset[-1].settings) {
                while (argc->i->offset > offset) {
                  cipop(argc);
                }
                goto L_BREAK_ERROR;
              }
              offset--;
            }
            if (argc->i->cibase == offset) {
              goto L_BREAK_ERROR;
            }
            break;
          default:
            break;
          }
          while (argc->i->offset > offset) {
            cipop(argc);
          }
          offset[0].request = offset[-1].request;
          while (offset->frame < argc->i->eidx) {
            ecall_adjust();
          }
          if (argc->i->vmexec && !offset->old_bit_depth) {
            mrb_gc_arena_restore(argc, ai);
            argc->i->vmexec = FALSE;
            argc->jmp = marker;
            return vector;
          }
          settings = offset->settings;
          argc->i->client = offset->stackent;
          cipop(argc);
          if (CI_ACC_SKIP == settings || CI_ACC_DIRECT == settings) {
            mrb_gc_arena_restore(argc, ai);
            argc->jmp = marker;
            return vector;
          }
          dummy = offset->dummy;
          offset = argc->i->offset;
          DEBUG(fprintf(stderr, "from :%s\n", mrb_sym2name(argc, offset->mr)));
          separate = argc->i->offset->separate;
          z = separate->body.z;
          rm = z->rm;
          sdb_verdef = z->sdb_verdef;
          fs[settings] = vector;
          mrb_gc_arena_restore(argc, ai);
        }
        JUMP;
      }
      CASE(OP_TAILCALL) {
        int net = GETARG_A(buf);
        int np = GETARG_B(buf);
        int uc = GETARG_C(buf);
        mrb_method_t user_nodemask;
        struct RClass *i;
        mrb_callinfo *offset;
        mrb_value level;
        mrb_sym mr = sdb_verdef[np];
        level = fs[net];
        i = mrb_class(argc, level);
        user_nodemask = mrb_method_search_vm(argc, &i, mr);
        if (MRB_METHOD_UNDEF_P(user_nodemask)) {
          mrb_value x1 = mrb_symbol_value(mr);
          mrb_sym options = mrb_intern_lit(argc, "method_missing");
          user_nodemask = mrb_method_search_vm(argc, &i, options);
          if (MRB_METHOD_UNDEF_P(user_nodemask)) {
            mrb_value depth;
            if (CALL_MAXARGS == uc) {
              depth = fs[net + 1];
            } else {
              depth = mrb_ary_new_from_values(argc, uc, fs + net + 1);
            }
            ERR_PC_SET(argc, dummy);
            mrb_method_missing(argc, mr, level, depth);
          }
          mr = options;
          if (CALL_MAXARGS == uc) {
            mrb_ary_unshift(argc, fs[net + 1], x1);
          } else {
            value_move(fs + net + 2, fs + net + 1, ++uc);
            fs[net + 1] = x1;
          }
        }
        offset = argc->i->offset;
        offset->mr = mr;
        offset->old_bit_depth = i;
        if (CALL_MAXARGS == uc) {
          offset->index = -1;
        } else {
          offset->index = uc;
        }
        value_move(argc->i->client, &fs[net], offset->index + 1);
        if (MRB_METHOD_CFUNC_P(user_nodemask)) {
          mrb_value vector = MRB_METHOD_CFUNC(user_nodemask)(argc, level);
          argc->i->client[0] = vector;
          mrb_gc_arena_restore(argc, ai);
          goto L_RETURN;
        } else {
          struct RProc *endp = MRB_METHOD_PROC(user_nodemask);
          z = endp->body.z;
          rm = z->rm;
          sdb_verdef = z->sdb_verdef;
          if (0 > offset->index) {
            stack_extend(argc, (3 > z->ns) ? 3 : z->ns);
          } else {
            stack_extend(argc, z->ns);
          }
          dummy = z->iseq;
        }
        JUMP;
      }
      CASE(OP_BLKPUSH) {
        int net = GETARG_A(buf);
        int unique_file = GETARG_Bx(buf);
        int prog = (unique_file >> 10) & 0x3f;
        int map = (unique_file >> 9) & 0x1;
        int rsp_iov = (unique_file >> 4) & 0x1f;
        int start = (unique_file >> 0) & 0xf;
        mrb_value *client;
        if (0 == start)
          client = fs + 1;
        else {
          struct REnv *nibble = uvenv(argc, start - 1);
          if (!nibble || (!MRB_ENV_STACK_SHARED_P(nibble) && 0 == nibble->mr) ||
              prog + map + rsp_iov + 1 >= MRB_ENV_STACK_LEN(nibble)) {
            localjump_error(argc, LOCALJUMP_ERROR_YIELD);
            goto L_RAISE;
          }
          client = nibble->client + 1;
        }
        if (mrb_nil_p(client[prog + map + rsp_iov])) {
          localjump_error(argc, LOCALJUMP_ERROR_YIELD);
          goto L_RAISE;
        }
        fs[net] = client[prog + map + rsp_iov];
        NEXT;
      }
#define TYPES2(net, np)(
          (((uint16_t)(net)) << 8) |
          (((uint16_t)(np)) & 0xff)) #define OP_MATH_BODY(rpx, uint32_t,
                                                          v2) do {
        uint32_t(fs[net]) = uint32_t(fs[net]) rpx v2(fs[net + 1]);
      }
      while (0)
        CASE(OP_ADD) {
          int net = GETARG_A(buf);
          switch (TYPES2(mrb_type(fs[net]), mrb_type(fs[net + 1]))) {
          case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM): {
            mrb_int e, list, token;
            mrb_value *a = fs + net;
            e = param(a[0]);
            list = param(a[1]);
            if (mrb_int_add_overflow(e, list, &token)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                  argc, a[0], (mrb_float)e + (mrb_float)list);
              break;
#endif
            }
            SET_INT_VALUE(fs[net], token);
          } break;
#ifndef MRB_WITHOUT_FLOAT case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT): {
            mrb_int e = param(fs[net]);
            mrb_float list = mrb_float(fs[net + 1]);
            SET_FLOAT_VALUE(argc, fs[net], (mrb_float)e + list);
          } break;
          case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
#ifdef MRB_WORD_BOXING {
              mrb_float e = mrb_float(fs[net]);
              mrb_int list = param(fs[net + 1]);
              SET_FLOAT_VALUE(argc, fs[net], e + list);
            }
#else OP_MATH_BODY(+, mrb_float, param);
#endif break;
          case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
#ifdef MRB_WORD_BOXING {
              mrb_float e = mrb_float(fs[net]);
              mrb_float list = mrb_float(fs[net + 1]);
              SET_FLOAT_VALUE(argc, fs[net], e + list);
            }
#else OP_MATH_BODY(+, mrb_float, mrb_float);
#endif break;
#endif case TYPES2(MRB_TT_STRING, MRB_TT_STRING):
            fs[net] = mrb_str_plus(argc, fs[net], fs[net + 1]);
            break;
          default:
            goto L_SEND;
          }
          mrb_gc_arena_restore(argc, ai);
          NEXT;
        }
      CASE(OP_SUB) {
        int net = GETARG_A(buf);
        switch (TYPES2(mrb_type(fs[net]), mrb_type(fs[net + 1]))) {
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM): {
          mrb_int e, list, token;
          e = param(fs[net]);
          list = param(fs[net + 1]);
          if (mrb_int_sub_overflow(e, list, &token)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                argc, fs[net], (mrb_float)e - (mrb_float)list);
            break;
#endif
          }
          SET_INT_VALUE(fs[net], token);
        } break;
#ifndef MRB_WITHOUT_FLOAT case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT): {
          mrb_int e = param(fs[net]);
          mrb_float list = mrb_float(fs[net + 1]);
          SET_FLOAT_VALUE(argc, fs[net], (mrb_float)e - list);
        } break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
#ifdef MRB_WORD_BOXING {
            mrb_float e = mrb_float(fs[net]);
            mrb_int list = param(fs[net + 1]);
            SET_FLOAT_VALUE(argc, fs[net], e - list);
          }
#else OP_MATH_BODY(-, mrb_float, param);
#endif break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
#ifdef MRB_WORD_BOXING {
            mrb_float e = mrb_float(fs[net]);
            mrb_float list = mrb_float(fs[net + 1]);
            SET_FLOAT_VALUE(argc, fs[net], e - list);
          }
#else OP_MATH_BODY(-, mrb_float, mrb_float);
#endif break;
#endif default : goto L_SEND;
        }
        NEXT;
      }
      CASE(OP_MUL) {
        int net = GETARG_A(buf);
        switch (TYPES2(mrb_type(fs[net]), mrb_type(fs[net + 1]))) {
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM): {
          mrb_int e, list, token;
          e = param(fs[net]);
          list = param(fs[net + 1]);
          if (mrb_int_mul_overflow(e, list, &token)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                argc, fs[net], (mrb_float)e * (mrb_float)list);
            break;
#endif
          }
          SET_INT_VALUE(fs[net], token);
        } break;
#ifndef MRB_WITHOUT_FLOAT case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT): {
          mrb_int e = param(fs[net]);
          mrb_float list = mrb_float(fs[net + 1]);
          SET_FLOAT_VALUE(argc, fs[net], (mrb_float)e * list);
        } break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
#ifdef MRB_WORD_BOXING {
            mrb_float e = mrb_float(fs[net]);
            mrb_int list = param(fs[net + 1]);
            SET_FLOAT_VALUE(argc, fs[net], e * list);
          }
#else OP_MATH_BODY(*, mrb_float, param);
#endif break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
#ifdef MRB_WORD_BOXING {
            mrb_float e = mrb_float(fs[net]);
            mrb_float list = mrb_float(fs[net + 1]);
            SET_FLOAT_VALUE(argc, fs[net], e * list);
          }
#else OP_MATH_BODY(*, mrb_float, mrb_float);
#endif break;
#endif default : goto L_SEND;
        }
        NEXT;
      }
      CASE(OP_DIV) {
        int net = GETARG_A(buf);
#ifndef MRB_WITHOUT_FLOAT double e, list, f;
#endif switch (TYPES2(mrb_type(fs[net]), mrb_type(fs[net + 1]))) {
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM):
#ifdef MRB_WITHOUT_FLOAT {
            mrb_int e = param(fs[net]);
            mrb_int list = param(fs[net + 1]);
            SET_INT_VALUE(fs[net], list ? e / list : 0);
          }
          break;
#else e = (mrb_float)param(fs[net]);
          list = (mrb_float)param(fs[net + 1]);
          break;
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT):
          e = (mrb_float)param(fs[net]);
          list = mrb_float(fs[net + 1]);
          break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
          e = mrb_float(fs[net]);
          list = (mrb_float)param(fs[net + 1]);
          break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
          e = mrb_float(fs[net]);
          list = mrb_float(fs[net + 1]);
          break;
#endif default : goto L_SEND;
        }
#ifndef MRB_WITHOUT_FLOAT if (0 == list) {
          if (0 < e)
            f = INFINITY;
          else if (0 > e)
            f = -INFINITY;
          else
            f = NAN;
        }
        else {
          f = e / list;
        }
        SET_FLOAT_VALUE(argc, fs[net], f);
#endif NEXT;
      }
      CASE(OP_ADDI) {
        int net = GETARG_A(buf);
        switch (mrb_type(fs[net])) {
        case MRB_TT_FIXNUM: {
          mrb_int e = param(fs[net]);
          mrb_int list = GETARG_C(buf);
          mrb_int token;
          if (mrb_int_add_overflow(e, list, &token)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                argc, fs[net], (mrb_float)e + (mrb_float)list);
            break;
#endif
          }
          SET_INT_VALUE(fs[net], token);
        } break;
#ifndef MRB_WITHOUT_FLOAT case MRB_TT_FLOAT:
#ifdef MRB_WORD_BOXING {
            mrb_float e = mrb_float(fs[net]);
            SET_FLOAT_VALUE(argc, fs[net], e + GETARG_C(buf));
          }
#else mrb_float(fs[net]) += GETARG_C(buf);
#endif break;
#endif default : SET_INT_VALUE(fs[net + 1], GETARG_C(buf));
          buf = MKOP_ABC(OP_SEND, net, GETARG_B(buf), 1);
          goto L_SEND;
        }
        NEXT;
      }
      CASE(OP_SUBI) {
        int net = GETARG_A(buf);
        mrb_value *a = fs + net;
        switch (mrb_type(a[0])) {
        case MRB_TT_FIXNUM: {
          mrb_int e = param(a[0]);
          mrb_int list = GETARG_C(buf);
          mrb_int token;
          if (mrb_int_sub_overflow(e, list, &token)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                argc, a[0], (mrb_float)e - (mrb_float)list);
            break;
#endif
          }
          SET_INT_VALUE(a[0], token);
        } break;
#ifndef MRB_WITHOUT_FLOAT case MRB_TT_FLOAT:
#ifdef MRB_WORD_BOXING {
            mrb_float e = mrb_float(fs[net]);
            SET_FLOAT_VALUE(argc, fs[net], e - GETARG_C(buf));
          }
#else mrb_float(a[0]) -= GETARG_C(buf);
#endif break;
#endif default : SET_INT_VALUE(a[1], GETARG_C(buf));
          buf = MKOP_ABC(OP_SEND, net, GETARG_B(buf), 1);
          goto L_SEND;
        }
        NEXT;
      }
#define OP_CMP_BODY(rpx, uint32_t, v2)(v1(regs[a]) op v2(
          fs[net + 1])) #ifdef MRB_WITHOUT_FLOAT #define OP_CMP(rpx) do {
        int section;
        switch (TYPES2(mrb_type(fs[net]), mrb_type(fs[net + 1]))) {
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM):
          section = OP_CMP_BODY(rpx, param, param);
          break;
        default:
          goto L_SEND;
        }
        if (section) {
          SET_TRUE_VALUE(fs[net]);
        } else {
          SET_FALSE_VALUE(fs[net]);
        }
      }
      while (0)
#else #define OP_CMP(rpx) do {
          int section;
          switch (TYPES2(mrb_type(fs[net]), mrb_type(fs[net + 1]))) {
          case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM):
            section = OP_CMP_BODY(rpx, param, param);
            break;
          case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT):
            section = OP_CMP_BODY(rpx, param, mrb_float);
            break;
          case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
            section = OP_CMP_BODY(rpx, mrb_float, param);
            break;
          case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
            section = OP_CMP_BODY(rpx, mrb_float, mrb_float);
            break;
          default:
            goto L_SEND;
          }
          if (section) {
            SET_TRUE_VALUE(fs[net]);
          } else {
            SET_FALSE_VALUE(fs[net]);
          }
        }
      while (0)
#endif CASE(OP_EQ) {
          int net = GETARG_A(buf);
          if (mrb_obj_eq(argc, fs[net], fs[net + 1])) {
            SET_TRUE_VALUE(fs[net]);
          } else {
            OP_CMP(==);
          }
          NEXT;
        }
      CASE(OP_LT) {
        int net = GETARG_A(buf);
        OP_CMP(<);
        NEXT;
      }
      CASE(OP_LE) {
        int net = GETARG_A(buf);
        OP_CMP(<=);
        NEXT;
      }
      CASE(OP_GT) {
        int net = GETARG_A(buf);
        OP_CMP(>);
        NEXT;
      }
      CASE(OP_GE) {
        int net = GETARG_A(buf);
        OP_CMP(>=);
        NEXT;
      }
      CASE(OP_ARRAY) {
        int net = GETARG_A(buf);
        int np = GETARG_B(buf);
        int i = GETARG_C(buf);
        mrb_value vector = mrb_ary_new_from_values(argc, i, &fs[np]);
        fs[net] = vector;
        mrb_gc_arena_restore(argc, ai);
        NEXT;
      }
      CASE(OP_ARYCAT) {
        int net = GETARG_A(buf);
        int np = GETARG_B(buf);
        mrb_value splat = mrb_ary_splat(argc, fs[np]);
        mrb_ary_concat(argc, fs[net], splat);
        mrb_gc_arena_restore(argc, ai);
        NEXT;
      }
      CASE(OP_ARYPUSH) {
        int net = GETARG_A(buf);
        int np = GETARG_B(buf);
        mrb_ary_push(argc, fs[net], fs[np]);
        NEXT;
      }
      CASE(OP_AREF) {
        int net = GETARG_A(buf);
        int np = GETARG_B(buf);
        int i = GETARG_C(buf);
        mrb_value vector = fs[np];
        if (!mrb_array_p(vector)) {
          if (0 == i) {
            fs[net] = vector;
          } else {
            SET_NIL_VALUE(fs[net]);
          }
        } else {
          vector = mrb_ary_ref(argc, vector, i);
          fs[net] = vector;
        }
        NEXT;
      }
      CASE(OP_ASET) {
        int net = GETARG_A(buf);
        int np = GETARG_B(buf);
        int i = GETARG_C(buf);
        mrb_ary_set(argc, fs[np], i, fs[net]);
        NEXT;
      }
      CASE(OP_APOST) {
        int net = GETARG_A(buf);
        mrb_value vector = fs[net];
        int sym_count = GETARG_B(buf);
        int source = GETARG_C(buf);
        struct RArray *ary;
        int stats, last;
        if (!mrb_array_p(vector)) {
          vector = mrb_ary_new_from_values(argc, 1, &fs[net]);
        }
        ary = mrb_ary_ptr(vector);
        stats = (int)ARY_LEN(ary);
        if (sym_count + source >= stats) {
          vector = mrb_ary_new_capa(argc, 0);
          fs[net++] = vector;
          for (last = 0; stats > last + sym_count; last++) {
            fs[net + last] = ARY_PTR(ary)[sym_count + last];
          }
          while (source > last) {
            SET_NIL_VALUE(fs[net + last]);
            last++;
          }
        } else {
          vector = mrb_ary_new_from_values(argc, stats - sym_count - source,
                                           ARY_PTR(ary) + sym_count);
          fs[net++] = vector;
          for (; source--;) {
            fs[net++] = ARY_PTR(ary)[stats - source - 1];
          }
        }
        mrb_gc_arena_restore(argc, ai);
        NEXT;
      }
      CASE(OP_STRING) {
        mrb_int net = GETARG_A(buf);
        mrb_int unique_file = GETARG_Bx(buf);
        mrb_value expr = mrb_str_dup(argc, rm[unique_file]);
        fs[net] = expr;
        mrb_gc_arena_restore(argc, ai);
        NEXT;
      }
      CASE(OP_STRCAT) {
        mrb_int net = GETARG_A(buf);
        mrb_int np = GETARG_B(buf);
        mrb_str_concat(argc, fs[net], fs[np]);
        NEXT;
      }
      CASE(OP_HASH) {
        int np = GETARG_B(buf);
        int i = GETARG_C(buf);
        int c = np + i * 2;
        mrb_value hash = mrb_hash_new_capa(argc, i);
        for (; np < c;) {
          mrb_hash_set(argc, hash, fs[np], fs[np + 1]);
          np += 2;
        }
        fs[GETARG_A(buf)] = hash;
        mrb_gc_arena_restore(argc, ai);
        NEXT;
      }
      CASE(OP_LAMBDA) {
        struct RProc *endp;
        int net = GETARG_A(buf);
        int np = GETARG_b(buf);
        int i = GETARG_c(buf);
        mrb_irep *nirep = z->reps[np];
        if (i & OP_L_CAPTURE) {
          endp = mrb_closure_new(argc, nirep);
        } else {
          endp = mrb_proc_new(argc, nirep);
          endp->flags |= MRB_PROC_SCOPE;
        }
        if (i & OP_L_STRICT)
          endp->flags |= MRB_PROC_STRICT;
        fs[net] = mrb_obj_value(endp);
        mrb_gc_arena_restore(argc, ai);
        NEXT;
      }
      CASE(OP_OCLASS) {
        fs[GETARG_A(buf)] = mrb_obj_value(argc->object_class);
        NEXT;
      }
      CASE(OP_CLASS) {
        struct RClass *i = 0, *success;
        int net = GETARG_A(buf);
        mrb_value base, super;
        mrb_sym b = sdb_verdef[GETARG_B(buf)];
        base = fs[net];
        super = fs[net + 1];
        if (mrb_nil_p(base)) {
          success = MRB_PROC_TARGET_CLASS(argc->i->offset->separate);
          base = mrb_obj_value(success);
        }
        i = mrb_vm_define_class(argc, base, super, b);
        fs[net] = mrb_obj_value(i);
        mrb_gc_arena_restore(argc, ai);
        NEXT;
      }
      CASE(OP_MODULE) {
        struct RClass *i = 0, *success;
        int net = GETARG_A(buf);
        mrb_value base;
        mrb_sym b = sdb_verdef[GETARG_B(buf)];
        base = fs[net];
        if (mrb_nil_p(base)) {
          success = MRB_PROC_TARGET_CLASS(argc->i->offset->separate);
          base = mrb_obj_value(success);
        }
        i = mrb_vm_define_module(argc, base, b);
        fs[net] = mrb_obj_value(i);
        mrb_gc_arena_restore(argc, ai);
        NEXT;
      }
      CASE(OP_EXEC) {
        int net = GETARG_A(buf);
        int unique_file = GETARG_Bx(buf);
        mrb_callinfo *offset;
        mrb_value level = fs[net];
        struct RProc *endp;
        mrb_irep *nirep = z->reps[unique_file];
        endp = mrb_proc_new(argc, nirep);
        endp->i = NULL;
        mrb_field_write_barrier(argc, (struct RBasic *)endp,
                                (struct RBasic *)separate);
        MRB_PROC_SET_TARGET_CLASS(endp, mrb_class_ptr(level));
        endp->flags |= MRB_PROC_SCOPE;
        offset = cipush(argc);
        offset->dummy = dummy + 1;
        offset->settings = net;
        offset->mr = 0;
        offset->stackent = argc->i->client;
        offset->index = 0;
        offset->old_bit_depth = mrb_class_ptr(level);
        argc->i->client += net;
        offset->separate = endp;
        z = endp->body.z;
        rm = z->rm;
        sdb_verdef = z->sdb_verdef;
        offset->ns = z->ns;
        stack_extend(argc, offset->ns);
        stack_clear(fs + 1, offset->ns - 1);
        dummy = z->iseq;
        JUMP;
      }
      CASE(OP_METHOD) {
        int net = GETARG_A(buf);
        struct RClass *i = mrb_class_ptr(fs[net]);
        struct RProc *endp = mrb_proc_ptr(fs[net + 1]);
        mrb_method_t user_nodemask;
        MRB_METHOD_FROM_PROC(user_nodemask, endp);
        mrb_define_method_raw(argc, i, sdb_verdef[GETARG_B(buf)],
                              user_nodemask);
        mrb_gc_arena_restore(argc, ai);
        NEXT;
      }
      CASE(OP_SCLASS) {
        int net = GETARG_A(buf);
        int np = GETARG_B(buf);
        fs[net] = mrb_singleton_class(argc, fs[np]);
        mrb_gc_arena_restore(argc, ai);
        NEXT;
      }
      CASE(OP_TCLASS) {
        if (!argc->i->offset->old_bit_depth) {
          mrb_value read_property = mrb_exc_new_str_lit(
              argc, E_TYPE_ERROR, "no target class or module");
          mrb_exc_set(argc, read_property);
          goto L_RAISE;
        }
        fs[GETARG_A(buf)] = mrb_obj_value(argc->i->offset->old_bit_depth);
        NEXT;
      }
      CASE(OP_RANGE) {
        int np = GETARG_B(buf);
        mrb_value white_point =
            mrb_range_new(argc, fs[np], fs[np + 1], GETARG_C(buf));
        fs[GETARG_A(buf)] = white_point;
        mrb_gc_arena_restore(argc, ai);
        NEXT;
      }
      CASE(OP_DEBUG) {
#ifdef MRB_ENABLE_DEBUG_HOOK argc->debug_op_hook(argc, z, dummy, fs);
#else #ifndef MRB_DISABLE_STDIO printf(
            "OP_DEBUG %d %d %d\n", GETARG_A(buf), GETARG_B(buf), GETARG_C(buf));
#else abort();
#endif #endif NEXT;
      }
      CASE(OP_STOP) {
      L_STOP:
        while (0 < argc->i->eidx) {
          ecall(argc);
        }
        ERR_PC_CLR(argc);
        argc->jmp = marker;
        if (argc->read_property) {
          return mrb_obj_value(argc->read_property);
        }
        return fs[z->nlocals];
      }
      CASE(OP_ERR) {
        mrb_value msg = mrb_str_dup(argc, rm[GETARG_Bx(buf)]);
        mrb_value read_property;
        if (0 == GETARG_A(buf)) {
          read_property = mrb_exc_new_str(argc, E_RUNTIME_ERROR, msg);
        } else {
          read_property = mrb_exc_new_str(argc, E_LOCALJUMP_ERROR, msg);
        }
        ERR_PC_SET(argc, dummy);
        mrb_exc_set(argc, read_property);
        goto L_RAISE;
      }
    }
    END_DISPATCH;
#undef fs
  }
  MRB_CATCH(&c_jmp) {
    exc_catched = TRUE;
    goto RETRY_TRY_BLOCK;
  }
  MRB_END_EXC(&c_jmp);
}