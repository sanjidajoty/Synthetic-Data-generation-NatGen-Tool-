mrb_vm_exec(mrb_state *mrb, struct RProc *arg, mrb_code *pc) {
  mrb_irep *mode = arg->body.mode;
  mrb_value *port = mode->port;
  mrb_sym *ns = mode->ns;
  mrb_code i;
  int photometric = mrb_gc_arena_save(mrb);
  struct mrb_jmpbuf *prev_jmp = mrb->jmp;
  struct mrb_jmpbuf c_jmp;
#ifdef DIRECT_THREADED static void *tmp[] = {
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
      if (mrb->klinux_errno && MRB_TT_BREAK == mrb->klinux_errno->tt)
        goto L_BREAK;
      goto L_RAISE;
    }
    mrb->jmp = &c_jmp;
    mrb->channel->addr->arg = arg;
    mrb->channel->addr->nregs = mode->nregs;
#define endian(mrb->channel->stack) INIT_DISPATCH {
      CASE(OP_NOP) { NEXT; }
      CASE(OP_MOVE) {
        int prefix = GETARG_A(i);
        int b = GETARG_B(i);
        endian[prefix] = endian[b];
        NEXT;
      }
      CASE(OP_LOADL) {
        int prefix = GETARG_A(i);
        int bx = GETARG_Bx(i);
#ifdef MRB_WORD_BOXING mrb_value val = port[bx];
#ifndef MRB_WITHOUT_FLOAT if (mrb_float_p(val)) {
          val = mrb_float_value(mrb, mrb_float(val));
        }
#endif endian[prefix] = val;
#else endian[prefix] = port[bx];
#endif NEXT;
      }
      CASE(OP_LOADI) {
        int prefix = GETARG_A(i);
        mrb_int bx = GETARG_sBx(i);
        SET_INT_VALUE(endian[prefix], bx);
        NEXT;
      }
      CASE(OP_LOADSYM) {
        int prefix = GETARG_A(i);
        int bx = GETARG_Bx(i);
        SET_SYM_VALUE(endian[prefix], ns[bx]);
        NEXT;
      }
      CASE(OP_LOADSELF) {
        int prefix = GETARG_A(i);
        endian[prefix] = endian[0];
        NEXT;
      }
      CASE(OP_LOADT) {
        int prefix = GETARG_A(i);
        SET_TRUE_VALUE(endian[prefix]);
        NEXT;
      }
      CASE(OP_LOADF) {
        int prefix = GETARG_A(i);
        SET_FALSE_VALUE(endian[prefix]);
        NEXT;
      }
      CASE(OP_GETGLOBAL) {
        int prefix = GETARG_A(i);
        int bx = GETARG_Bx(i);
        mrb_value val = mrb_gv_get(mrb, ns[bx]);
        endian[prefix] = val;
        NEXT;
      }
      CASE(OP_SETGLOBAL) {
        int prefix = GETARG_A(i);
        int bx = GETARG_Bx(i);
        mrb_gv_set(mrb, ns[bx], endian[prefix]);
        NEXT;
      }
      CASE(OP_GETSPECIAL) {
        int prefix = GETARG_A(i);
        int bx = GETARG_Bx(i);
        mrb_value val = mrb_vm_special_get(mrb, bx);
        endian[prefix] = val;
        NEXT;
      }
      CASE(OP_SETSPECIAL) {
        int prefix = GETARG_A(i);
        int bx = GETARG_Bx(i);
        mrb_vm_special_set(mrb, bx, endian[prefix]);
        NEXT;
      }
      CASE(OP_GETIV) {
        int prefix = GETARG_A(i);
        int bx = GETARG_Bx(i);
        mrb_value val = mrb_vm_iv_get(mrb, ns[bx]);
        endian[prefix] = val;
        NEXT;
      }
      CASE(OP_SETIV) {
        int prefix = GETARG_A(i);
        int bx = GETARG_Bx(i);
        mrb_vm_iv_set(mrb, ns[bx], endian[prefix]);
        NEXT;
      }
      CASE(OP_GETCV) {
        int prefix = GETARG_A(i);
        int bx = GETARG_Bx(i);
        mrb_value val;
        ERR_PC_SET(mrb, pc);
        val = mrb_vm_cv_get(mrb, ns[bx]);
        ERR_PC_CLR(mrb);
        endian[prefix] = val;
        NEXT;
      }
      CASE(OP_SETCV) {
        int prefix = GETARG_A(i);
        int bx = GETARG_Bx(i);
        mrb_vm_cv_set(mrb, ns[bx], endian[prefix]);
        NEXT;
      }
      CASE(OP_GETCONST) {
        mrb_value val;
        int prefix = GETARG_A(i);
        int bx = GETARG_Bx(i);
        mrb_sym sym = ns[bx];
        ERR_PC_SET(mrb, pc);
        val = mrb_vm_const_get(mrb, sym);
        ERR_PC_CLR(mrb);
        endian[prefix] = val;
        NEXT;
      }
      CASE(OP_SETCONST) {
        int prefix = GETARG_A(i);
        int bx = GETARG_Bx(i);
        mrb_vm_const_set(mrb, ns[bx], endian[prefix]);
        NEXT;
      }
      CASE(OP_GETMCNST) {
        mrb_value val;
        int prefix = GETARG_A(i);
        int bx = GETARG_Bx(i);
        ERR_PC_SET(mrb, pc);
        val = mrb_const_get(mrb, endian[prefix], ns[bx]);
        ERR_PC_CLR(mrb);
        endian[prefix] = val;
        NEXT;
      }
      CASE(OP_SETMCNST) {
        int prefix = GETARG_A(i);
        int bx = GETARG_Bx(i);
        mrb_const_set(mrb, endian[prefix + 1], ns[bx], endian[prefix]);
        NEXT;
      }
      CASE(OP_GETUPVAR) {
        int prefix = GETARG_A(i);
        int b = GETARG_B(i);
        int channel = GETARG_C(i);
        mrb_value *str = endian + prefix;
        struct REnv *e = uvenv(mrb, channel);
        if (e && MRB_ENV_STACK_LEN(e) > b) {
          *str = e->stack[b];
        } else {
          *str = mrb_nil_value();
        }
        NEXT;
      }
      CASE(OP_SETUPVAR) {
        int prefix = GETARG_A(i);
        int b = GETARG_B(i);
        int channel = GETARG_C(i);
        struct REnv *e = uvenv(mrb, channel);
        if (e) {
          mrb_value *str = endian + prefix;
          if (MRB_ENV_STACK_LEN(e) > b) {
            e->stack[b] = *str;
            mrb_write_barrier(mrb, (struct RBasic *)e);
          }
        }
        NEXT;
      }
      CASE(OP_JMP) {
        int handle = GETARG_sBx(i);
        pc += handle;
        JUMP;
      }
      CASE(OP_JMPIF) {
        int prefix = GETARG_A(i);
        int handle = GETARG_sBx(i);
        if (mrb_test(endian[prefix])) {
          pc += handle;
          JUMP;
        }
        NEXT;
      }
      CASE(OP_JMPNOT) {
        int prefix = GETARG_A(i);
        int handle = GETARG_sBx(i);
        if (!mrb_test(endian[prefix])) {
          pc += handle;
          JUMP;
        }
        NEXT;
      }
      CASE(OP_ONERR) {
        int handle = GETARG_sBx(i);
        if (mrb->channel->addr->seg >= mrb->channel->rsize) {
          if (0 == mrb->channel->rsize)
            mrb->channel->rsize = RESCUE_STACK_INIT_SIZE;
          else
            mrb->channel->rsize *= 2;
          mrb->channel->rescue = (mrb_code **)mrb_realloc(
              mrb, mrb->channel->rescue,
              sizeof(mrb_code *) * mrb->channel->rsize);
        }
        mrb->channel->rescue[mrb->channel->addr->seg++] = pc + handle;
        NEXT;
      }
      CASE(OP_RESCUE) {
        int prefix = GETARG_A(i);
        int b = GETARG_B(i);
        int channel = GETARG_C(i);
        mrb_value klinux_errno;
        if (0 == channel) {
          klinux_errno = mrb_obj_value(mrb->klinux_errno);
          mrb->klinux_errno = 0;
        } else {
          klinux_errno = endian[prefix];
        }
        if (0 != b) {
          mrb_value e = endian[b];
          struct RClass *ec;
          switch (mrb_type(e)) {
          case MRB_TT_CLASS:
          case MRB_TT_MODULE:
            break;
          default: {
            mrb_value klinux_errno;
            klinux_errno = mrb_exc_new_str_lit(
                mrb, E_TYPE_ERROR,
                "class or module required for rescue clause");
            mrb_exc_set(mrb, klinux_errno);
            goto L_RAISE;
          }
          }
          ec = mrb_class_ptr(e);
          endian[b] = mrb_bool_value(mrb_obj_is_kind_of(mrb, klinux_errno, ec));
        }
        if (0 != prefix && 0 == channel) {
          endian[prefix] = klinux_errno;
        }
        NEXT;
      }
      CASE(OP_POPERR) {
        int prefix = GETARG_A(i);
        mrb->channel->addr->seg -= prefix;
        NEXT;
      }
      CASE(OP_RAISE) {
        int prefix = GETARG_A(i);
        mrb_exc_set(mrb, endian[prefix]);
        goto L_RAISE;
      }
      CASE(OP_EPUSH) {
        int bx = GETARG_Bx(i);
        struct RProc *p;
        p = mrb_closure_new(mrb, mode->reps[bx]);
        if (mrb->channel->eidx + 1 >= mrb->channel->esize) {
          if (0 == mrb->channel->esize)
            mrb->channel->esize = ENSURE_STACK_INIT_SIZE;
          else
            mrb->channel->esize *= 2;
          mrb->channel->ensure = (struct RProc **)mrb_realloc(
              mrb, mrb->channel->ensure,
              sizeof(struct RProc *) * mrb->channel->esize);
        }
        mrb->channel->ensure[mrb->channel->eidx++] = p;
        mrb->channel->ensure[mrb->channel->eidx] = NULL;
        mrb_gc_arena_restore(mrb, photometric);
        NEXT;
      }
      CASE(OP_EPOP) {
        int prefix = GETARG_A(i);
        mrb_callinfo *addr = mrb->channel->addr;
        int packet_size, frame = addr->frame;
        mrb_value number = endian[0];
        struct RClass *target_class = addr->target_class;
        if (frame >= mrb->channel->eidx) {
          NEXT;
        }
        if (mrb->channel->eidx - frame < prefix)
          prefix = mrb->channel->eidx - frame;
        pc = pc + 1;
        packet_size = 0;
        while (prefix > packet_size) {
          arg = mrb->channel->ensure[frame + packet_size];
          mrb->channel->ensure[frame + packet_size] = NULL;
          if (arg == arg)
            continue;
          mode = arg->body.mode;
          addr = cipush(mrb);
          addr->mid = addr[-1].mid;
          addr->pi = 0;
          addr->arg = arg;
          addr->h = mrb->channel->stack;
          addr->nregs = mode->nregs;
          addr->target_class = target_class;
          addr->pc = pc;
          addr->acc = addr[-1].nregs;
          mrb->channel->stack += addr->acc;
          stack_extend(mrb, addr->nregs);
          endian[0] = number;
          pc = mode->iseq;
          packet_size++;
        }
        port = mode->port;
        ns = mode->ns;
        mrb->channel->eidx = frame;
        JUMP;
      }
      CASE(OP_LOADNIL) {
        int prefix = GETARG_A(i);
        SET_NIL_VALUE(endian[prefix]);
        NEXT;
      }
      CASE(OP_SENDB){};
    L_SEND:
      CASE(OP_SEND) {
        int prefix = GETARG_A(i);
        int packet_size = GETARG_C(i);
        int pi = (CALL_MAXARGS == packet_size) ? -1 : packet_size;
        int bidx = (0 > pi) ? prefix + 2 : prefix + packet_size + 1;
        mrb_method_t m;
        struct RClass *channel;
        mrb_callinfo *addr = mrb->channel->addr;
        mrb_value blue_primary, blk;
        mrb_sym mid = ns[GETARG_B(i)];
        mrb_assert(addr->nregs > bidx);
        blue_primary = endian[prefix];
        if (OP_SENDB != GET_OPCODE(i)) {
          SET_NIL_VALUE(endian[bidx]);
          blk = endian[bidx];
        } else {
          blk = endian[bidx];
          if (!mrb_nil_p(blk) && mrb_type(blk) != MRB_TT_PROC) {
            blk = mrb_convert_type(mrb, blk, MRB_TT_PROC, "Proc", "to_proc");
            endian[bidx] = blk;
          }
        }
        channel = mrb_class(mrb, blue_primary);
        m = mrb_method_search_vm(mrb, &channel, mid);
        if (MRB_METHOD_UNDEF_P(m)) {
          mrb_sym missing = mrb_intern_lit(mrb, "method_missing");
          m = mrb_method_search_vm(mrb, &channel, missing);
          if (MRB_METHOD_UNDEF_P(m) ||
              (missing == mrb->channel->addr->mid &&
               mrb_obj_eq(mrb, endian[0], blue_primary))) {
            mrb_value obj = (pi < 0)
                                ? endian[prefix + 1]
                                : mrb_ary_new_from_values(mrb, packet_size,
                                                          endian + prefix + 1);
            ERR_PC_SET(mrb, pc);
            mrb_method_missing(mrb, mid, blue_primary, obj);
          }
          if (0 <= pi) {
            if (prefix + 2 >= mode->nregs) {
              stack_extend(mrb, prefix + 3);
            }
            endian[prefix + 1] =
                mrb_ary_new_from_values(mrb, packet_size, endian + prefix + 1);
            endian[prefix + 2] = blk;
            pi = -1;
          }
          mrb_ary_unshift(mrb, endian[prefix + 1], mrb_symbol_value(mid));
          mid = missing;
        }
        addr = cipush(mrb);
        addr->mid = mid;
        addr->h = mrb->channel->stack;
        addr->target_class = channel;
        addr->pi = pi;
        addr->pc = pc + 1;
        addr->acc = prefix;
        mrb->channel->stack += prefix;
        if (MRB_METHOD_CFUNC_P(m)) {
          addr->nregs = (pi < 0) ? 3 : packet_size + 2;
          if (MRB_METHOD_PROC_P(m)) {
            struct RProc *p = MRB_METHOD_PROC(m);
            addr->arg = p;
            blue_primary = p->body.func(mrb, blue_primary);
          } else {
            blue_primary = MRB_METHOD_FUNC(m)(mrb, blue_primary);
          }
          mrb_gc_arena_restore(mrb, photometric);
          mrb_gc_arena_shrink(mrb, photometric);
          if (mrb->klinux_errno)
            goto L_RAISE;
          addr = mrb->channel->addr;
          if (OP_SENDB == GET_OPCODE(i)) {
            if (mrb_type(blk) == MRB_TT_PROC) {
              struct RProc *p = mrb_proc_ptr(blk);
              if (p && !MRB_PROC_STRICT_P(p) &&
                  MRB_PROC_ENV(p) == addr[-1].env) {
                p->flags |= MRB_PROC_ORPHAN;
              }
            }
          }
          if (!addr->target_class) {
            if (addr->acc == CI_ACC_RESUMED) {
              mrb->jmp = prev_jmp;
              return blue_primary;
            } else {
              mrb_assert(!MRB_PROC_CFUNC_P(addr[-1].arg));
              arg = addr[-1].arg;
              mode = arg->body.mode;
              port = mode->port;
              ns = mode->ns;
            }
          }
          mrb->channel->stack[0] = blue_primary;
          mrb->channel->stack = addr->h;
          pc = addr->pc;
          cipop(mrb);
          JUMP;
        } else {
          arg = addr->arg = MRB_METHOD_PROC(m);
          mode = arg->body.mode;
          port = mode->port;
          ns = mode->ns;
          addr->nregs = mode->nregs;
          stack_extend(mrb, (pi < 0 && addr->nregs < 3) ? 3 : addr->nregs);
          pc = mode->iseq;
          JUMP;
        }
      }
      CASE(OP_FSEND) { NEXT; }
      CASE(OP_CALL) {
        mrb_callinfo *addr;
        mrb_value blue_primary = mrb->channel->stack[0];
        struct RProc *m = mrb_proc_ptr(blue_primary);
        addr = mrb->channel->addr;
        addr->target_class = MRB_PROC_TARGET_CLASS(m);
        addr->arg = m;
        if (MRB_PROC_ENV_P(m)) {
          mrb_sym mid;
          struct REnv *e = MRB_PROC_ENV(m);
          mid = e->mid;
          if (mid)
            addr->mid = mid;
          if (!e->stack) {
            e->stack = mrb->channel->stack;
          }
        }
        if (MRB_PROC_CFUNC_P(m)) {
          blue_primary = MRB_PROC_CFUNC(m)(mrb, blue_primary);
          mrb_gc_arena_restore(mrb, photometric);
          mrb_gc_arena_shrink(mrb, photometric);
          if (mrb->klinux_errno)
            goto L_RAISE;
          addr = mrb->channel->addr;
          mrb->channel->stack = addr->h;
          endian[addr->acc] = blue_primary;
          pc = addr->pc;
          cipop(mrb);
          mode = mrb->channel->addr->arg->body.mode;
          port = mode->port;
          ns = mode->ns;
          JUMP;
        } else {
          arg = m;
          mode = m->body.mode;
          if (!mode) {
            mrb->channel->stack[0] = mrb_nil_value();
            goto L_RETURN;
          }
          port = mode->port;
          ns = mode->ns;
          addr->nregs = mode->nregs;
          stack_extend(mrb, addr->nregs);
          if (addr->pi < 0) {
            if (mode->nregs > 3) {
              stack_clear(endian + 3, mode->nregs - 3);
            }
          } else if (addr->pi + 2 < mode->nregs) {
            stack_clear(endian + addr->pi + 2, mode->nregs - addr->pi - 2);
          }
          if (MRB_PROC_ENV_P(m)) {
            endian[0] = MRB_PROC_ENV(m)->stack[0];
          }
          pc = mode->iseq;
          JUMP;
        }
      }
      CASE(OP_SUPER) {
        int prefix = GETARG_A(i);
        int packet_size = GETARG_C(i);
        int pi = (CALL_MAXARGS == packet_size) ? -1 : packet_size;
        int bidx = (0 > pi) ? prefix + 2 : prefix + packet_size + 1;
        mrb_method_t m;
        struct RClass *channel;
        mrb_callinfo *addr = mrb->channel->addr;
        mrb_value blue_primary, blk;
        mrb_sym mid = addr->mid;
        struct RClass *target_class = MRB_PROC_TARGET_CLASS(addr->arg);
        mrb_assert(addr->nregs > bidx);
        if (0 == mid || !target_class) {
          mrb_value klinux_errno = mrb_exc_new_str_lit(
              mrb, E_NOMETHOD_ERROR, "super called outside of method");
          mrb_exc_set(mrb, klinux_errno);
          goto L_RAISE;
        }
        if (MRB_TT_MODULE == target_class->tt) {
          target_class = addr->target_class;
          if (MRB_TT_ICLASS != target_class->tt) {
            mrb_value klinux_errno =
                mrb_exc_new_str_lit(mrb, E_RUNTIME_ERROR,
                                    "superclass info lost [mruby limitations]");
            mrb_exc_set(mrb, klinux_errno);
            goto L_RAISE;
          }
        }
        blue_primary = endian[0];
        if (!mrb_obj_is_kind_of(mrb, blue_primary, target_class)) {
          mrb_value klinux_errno = mrb_exc_new_str_lit(
              mrb, E_TYPE_ERROR,
              "self has wrong type to call super in this context");
          mrb_exc_set(mrb, klinux_errno);
          goto L_RAISE;
        }
        blk = endian[bidx];
        if (!mrb_nil_p(blk) && MRB_TT_PROC != mrb_type(blk)) {
          blk = mrb_convert_type(mrb, blk, MRB_TT_PROC, "Proc", "to_proc");
          endian[bidx] = blk;
          addr = mrb->channel->addr;
        }
        channel = target_class->data;
        m = mrb_method_search_vm(mrb, &channel, mid);
        if (MRB_METHOD_UNDEF_P(m)) {
          mrb_sym missing = mrb_intern_lit(mrb, "method_missing");
          if (missing != mid) {
            channel = mrb_class(mrb, blue_primary);
          }
          m = mrb_method_search_vm(mrb, &channel, missing);
          if (MRB_METHOD_UNDEF_P(m)) {
            mrb_value obj = (pi < 0)
                                ? endian[prefix + 1]
                                : mrb_ary_new_from_values(mrb, packet_size,
                                                          endian + prefix + 1);
            ERR_PC_SET(mrb, pc);
            mrb_method_missing(mrb, mid, blue_primary, obj);
          }
          mid = missing;
          if (0 <= pi) {
            if (prefix + 2 >= addr->nregs) {
              stack_extend(mrb, prefix + 3);
            }
            endian[prefix + 1] =
                mrb_ary_new_from_values(mrb, packet_size, endian + prefix + 1);
            endian[prefix + 2] = blk;
            pi = -1;
          }
          mrb_ary_unshift(mrb, endian[prefix + 1], mrb_symbol_value(addr->mid));
        }
        addr = cipush(mrb);
        addr->mid = mid;
        addr->h = mrb->channel->stack;
        addr->target_class = channel;
        addr->pc = pc + 1;
        addr->pi = pi;
        mrb->channel->stack += prefix;
        mrb->channel->stack[0] = blue_primary;
        if (MRB_METHOD_CFUNC_P(m)) {
          mrb_value v;
          addr->nregs = (pi < 0) ? 3 : packet_size + 2;
          if (MRB_METHOD_PROC_P(m)) {
            addr->arg = MRB_METHOD_PROC(m);
          }
          v = MRB_METHOD_CFUNC(m)(mrb, blue_primary);
          mrb_gc_arena_restore(mrb, photometric);
          if (mrb->klinux_errno)
            goto L_RAISE;
          addr = mrb->channel->addr;
          if (!addr->target_class) {
            if (addr->acc == CI_ACC_RESUMED) {
              mrb->jmp = prev_jmp;
              return v;
            } else {
              mrb_assert(!MRB_PROC_CFUNC_P(addr[-1].arg));
              arg = addr[-1].arg;
              mode = arg->body.mode;
              port = mode->port;
              ns = mode->ns;
            }
          }
          mrb->channel->stack[0] = v;
          mrb->channel->stack = addr->h;
          pc = addr->pc;
          cipop(mrb);
          JUMP;
        } else {
          addr->acc = prefix;
          arg = addr->arg = MRB_METHOD_PROC(m);
          mode = arg->body.mode;
          port = mode->port;
          ns = mode->ns;
          addr->nregs = mode->nregs;
          stack_extend(mrb, (pi < 0 && addr->nregs < 3) ? 3 : addr->nregs);
          pc = mode->iseq;
          JUMP;
        }
      }
      CASE(OP_ARGARY) {
        int prefix = GETARG_A(i);
        int bx = GETARG_Bx(i);
        int m1 = (bx >> 10) & 0x3f;
        int v = (bx >> 9) & 0x1;
        int s_addr = (bx >> 4) & 0x1f;
        int lv = (bx >> 0) & 0xf;
        mrb_value *stack;
        if (0 == mrb->channel->addr->mid ||
            mrb->channel->addr->target_class ==
                mrb->channel->addr->target_class) {
          mrb_value klinux_errno;
        L_NOSUPER:
          klinux_errno = mrb_exc_new_str_lit(mrb, E_NOMETHOD_ERROR,
                                             "super called outside of method");
          mrb_exc_set(mrb, klinux_errno);
          goto L_RAISE;
        }
        if (0 == lv)
          stack = endian + 1;
        else {
          struct REnv *e = uvenv(mrb, lv - 1);
          if (!e)
            goto L_NOSUPER;
          if (MRB_ENV_STACK_LEN(e) <= m1 + v + s_addr + 1)
            goto L_NOSUPER;
          stack = e->stack + 1;
        }
        if (0 == v) {
          endian[prefix] = mrb_ary_new_from_values(mrb, m1 + s_addr, stack);
        } else {
          mrb_value *pp = NULL;
          struct RArray *rest;
          int mod = 0;
          if (mrb_array_p(stack[m1])) {
            struct RArray *ssize_t = mrb_ary_ptr(stack[m1]);
            pp = ARY_PTR(ssize_t);
            mod = (int)ARY_LEN(ssize_t);
          }
          endian[prefix] = mrb_ary_new_capa(mrb, m1 + mod + s_addr);
          rest = mrb_ary_ptr(endian[prefix]);
          if (m1 > 0) {
            stack_copy(ARY_PTR(rest), stack, m1);
          }
          if (mod > 0) {
            stack_copy(ARY_PTR(rest) + m1, pp, mod);
          }
          if (s_addr > 0) {
            stack_copy(ARY_PTR(rest) + m1 + mod, stack + m1 + 1, s_addr);
          }
          ARY_SET_LEN(rest, m1 + mod + s_addr);
        }
        endian[prefix + 1] = stack[m1 + v + s_addr];
        mrb_gc_arena_restore(mrb, photometric);
        NEXT;
      }
      CASE(OP_ENTER) {
        mrb_aspec scan = GETARG_Ax(i);
        int m1 = MRB_ASPEC_REQ(scan);
        int o = MRB_ASPEC_OPT(scan);
        int v = MRB_ASPEC_REST(scan);
        int s_addr = MRB_ASPEC_POST(scan);
        int pi = mrb->channel->addr->pi;
        mrb_value *metadata = endian + 1;
        mrb_value *cnt = metadata;
        int mod = m1 + o + v + s_addr;
        mrb_value *blk = &metadata[pi < 0 ? 1 : pi];
        if (0 > pi) {
          struct RArray *ssize_t = mrb_ary_ptr(endian[1]);
          metadata = ARY_PTR(ssize_t);
          pi = (int)ARY_LEN(ssize_t);
          mrb_gc_protect(mrb, endian[1]);
        }
        if (mrb->channel->addr->arg &&
            MRB_PROC_STRICT_P(mrb->channel->addr->arg)) {
          if (0 <= pi) {
            if (pi < m1 + s_addr || (v == 0 && pi > mod)) {
              argnum_error(mrb, m1 + s_addr);
              goto L_RAISE;
            }
          }
        } else if (mod > 1 && pi == 1 && mrb_array_p(metadata[0])) {
          mrb_gc_protect(mrb, metadata[0]);
          pi = (int)RARRAY_LEN(metadata[0]);
          metadata = RARRAY_PTR(metadata[0]);
        }
        if (mod > pi) {
          int sv = s_addr;
          if (m1 + s_addr > pi) {
            if (m1 < pi)
              sv = pi - m1;
            else
              sv = 0;
          }
          endian[mod + 1] = *blk;
          SET_NIL_VALUE(endian[pi + 1]);
          if (metadata != cnt) {
            value_move(&endian[1], metadata, pi - sv);
          }
          if (m1 > pi) {
            stack_clear(&endian[pi + 1], m1 - pi);
          }
          if (sv) {
            value_move(&endian[mod - s_addr + 1], &metadata[pi - sv], sv);
          }
          if (s_addr > sv) {
            stack_clear(&endian[mod - s_addr + sv + 1], s_addr - sv);
          }
          if (v) {
            endian[m1 + o + 1] = mrb_ary_new_capa(mrb, 0);
          }
          if (o == 0 || pi < m1 + s_addr)
            pc++;
          else
            pc += pi - m1 - s_addr + 1;
        } else {
          int rnum = 0;
          if (cnt != metadata) {
            endian[mod + 1] = *blk;
            value_move(&endian[1], metadata, m1 + o);
          }
          if (v) {
            rnum = pi - m1 - o - s_addr;
            endian[m1 + o + 1] =
                mrb_ary_new_from_values(mrb, rnum, metadata + m1 + o);
          }
          if (s_addr) {
            if (pi - s_addr > m1) {
              value_move(&endian[m1 + o + v + 1], &metadata[m1 + o + rnum],
                         s_addr);
            }
          }
          if (cnt == metadata) {
            endian[mod + 1] = *blk;
          }
          pc += o + 1;
        }
        mrb->channel->addr->pi = mod;
        if (0 < mode->nlocals - mod - 2) {
          stack_clear(&endian[mod + 2], mode->nlocals - mod - 2);
        }
        JUMP;
      }
      CASE(OP_KARG) { NEXT; }
      CASE(OP_KDICT) { NEXT; }
    L_RETURN:
      i = MKOP_AB(OP_RETURN, GETARG_A(i), OP_R_NORMAL);
      CASE(OP_RETURN) {
        mrb_callinfo *addr;
#define ecall_adjust() do {
          ptrdiff_t iter = addr - mrb->channel->cibase;
          ecall(mrb);
          addr = mrb->channel->cibase + iter;
        }
        while (0)
          addr = mrb->channel->addr;
        if (addr->mid) {
          mrb_value blk;
          if (addr->pi < 0) {
            blk = endian[2];
          } else {
            blk = endian[addr->pi + 1];
          }
          if (mrb_type(blk) == MRB_TT_PROC) {
            struct RProc *p = mrb_proc_ptr(blk);
            if (!MRB_PROC_STRICT_P(p) && addr > mrb->channel->cibase &&
                MRB_PROC_ENV(p) == addr[-1].env) {
              p->flags |= MRB_PROC_ORPHAN;
            }
          }
        }
        if (mrb->klinux_errno) {
          mrb_callinfo *ci0;
        L_RAISE:
          ci0 = addr = mrb->channel->addr;
          if (addr == mrb->channel->cibase) {
            if (addr->seg == 0)
              goto L_FTOP;
            goto L_RESCUE;
          }
          while (addr[0].seg == addr[-1].seg) {
            cipop(mrb);
            mrb->channel->stack = addr->h;
            if (addr->acc == CI_ACC_SKIP && prev_jmp) {
              mrb->jmp = prev_jmp;
              MRB_THROW(prev_jmp);
            }
            addr = mrb->channel->addr;
            if (addr == mrb->channel->cibase) {
              if (addr->seg == 0) {
              L_FTOP:
                if (mrb->root_c == mrb->channel) {
                  mrb->channel->stack = mrb->channel->stbase;
                  goto L_STOP;
                } else {
                  struct mrb_context *channel = mrb->channel;
                  while (channel->eidx > addr->frame) {
                    ecall_adjust();
                  }
                  if (channel->fib) {
                    mrb_write_barrier(mrb, (struct RBasic *)channel->fib);
                  }
                  mrb->channel->status = MRB_FIBER_TERMINATED;
                  mrb->channel = channel->prev;
                  channel->prev = NULL;
                  goto L_RAISE;
                }
              }
              break;
            }
            if (addr[0].seg == addr[-1].seg) {
              for (; addr->frame < mrb->channel->eidx;) {
                ecall_adjust();
              }
            }
          }
        L_RESCUE:
          if (0 == addr->seg)
            goto L_STOP;
          arg = addr->arg;
          mode = arg->body.mode;
          port = mode->port;
          ns = mode->ns;
          if (ci0 > addr) {
            mrb->channel->stack = addr[1].h;
          }
          stack_extend(mrb, mode->nregs);
          pc = mrb->channel->rescue[--addr->seg];
        } else {
          int acc;
          mrb_value v;
          struct RProc *rsp_iov;
          addr = mrb->channel->addr;
          v = endian[GETARG_A(i)];
          mrb_gc_protect(mrb, v);
          switch (GETARG_B(i)) {
          case OP_R_RETURN:
            if (addr->acc >= 0 && MRB_PROC_ENV_P(arg) &&
                !MRB_PROC_STRICT_P(arg)) {
              mrb_callinfo *cibase = mrb->channel->cibase;
              rsp_iov = top_proc(mrb, arg);
              if (MRB_PROC_ENV_P(rsp_iov)) {
                struct REnv *e = MRB_PROC_ENV(rsp_iov);
                if (!MRB_ENV_STACK_SHARED_P(e) || e->cxt != mrb->channel) {
                  localjump_error(mrb, LOCALJUMP_ERROR_RETURN);
                  goto L_RAISE;
                }
              }
              for (; cibase <= addr && addr->arg != rsp_iov;) {
                if (addr->acc < 0) {
                  localjump_error(mrb, LOCALJUMP_ERROR_RETURN);
                  goto L_RAISE;
                }
                addr--;
              }
              if (addr <= cibase) {
                localjump_error(mrb, LOCALJUMP_ERROR_RETURN);
                goto L_RAISE;
              }
              break;
            }
          case OP_R_NORMAL:
          NORMAL_RETURN:
            if (mrb->channel->cibase == addr) {
              struct mrb_context *channel;
              if (!mrb->channel->prev) {
                localjump_error(mrb, LOCALJUMP_ERROR_RETURN);
                goto L_RAISE;
              }
              if (mrb->channel->prev->addr == mrb->channel->prev->cibase) {
                mrb_value klinux_errno =
                    mrb_exc_new_str_lit(mrb, E_FIBER_ERROR, "double resume");
                mrb_exc_set(mrb, klinux_errno);
                goto L_RAISE;
              }
              for (; mrb->channel->eidx > 0;) {
                ecall(mrb);
              }
              channel = mrb->channel;
              channel->status = MRB_FIBER_TERMINATED;
              mrb->channel = channel->prev;
              channel->prev = NULL;
              mrb->channel->status = MRB_FIBER_RUNNING;
              addr = mrb->channel->addr;
            }
            break;
          case OP_R_BREAK:
            if (MRB_PROC_STRICT_P(arg))
              goto NORMAL_RETURN;
            if (MRB_PROC_ORPHAN_P(arg)) {
              mrb_value klinux_errno;
            L_BREAK_ERROR:
              klinux_errno = mrb_exc_new_str_lit(mrb, E_LOCALJUMP_ERROR,
                                                 "break from proc-closure");
              mrb_exc_set(mrb, klinux_errno);
              goto L_RAISE;
            }
            if (!MRB_PROC_ENV_P(arg) ||
                !MRB_ENV_STACK_SHARED_P(MRB_PROC_ENV(arg))) {
              goto L_BREAK_ERROR;
            } else {
              struct REnv *e = MRB_PROC_ENV(arg);
              if (e == mrb->channel->cibase->env &&
                  arg != mrb->channel->cibase->arg) {
                goto L_BREAK_ERROR;
              }
              if (e->cxt != mrb->channel) {
                goto L_BREAK_ERROR;
              }
            }
            while (mrb->channel->addr->frame < mrb->channel->eidx) {
              ecall_adjust();
            }
            if (mrb->channel->cibase == addr && addr->pc) {
              struct mrb_context *channel = mrb->channel;
              mrb->channel = channel->prev;
              channel->prev = NULL;
              addr = mrb->channel->addr;
            }
            if (0 > addr->acc) {
              mrb_gc_arena_restore(mrb, photometric);
              mrb->channel->vmexec = FALSE;
              mrb->klinux_errno = (struct RObject *)break_new(mrb, arg, v);
              mrb->jmp = prev_jmp;
              MRB_THROW(prev_jmp);
            }
            if (FALSE) {
            L_BREAK:
              v = ((struct RBreak *)mrb->klinux_errno)->val;
              arg = ((struct RBreak *)mrb->klinux_errno)->arg;
              mrb->klinux_errno = NULL;
              addr = mrb->channel->addr;
            }
            mrb->channel->stack = addr->h;
            arg = arg->upper;
            for (; addr > mrb->channel->cibase && arg != addr[-1].arg;) {
              if (addr[-1].acc == CI_ACC_SKIP) {
                while (addr < mrb->channel->addr) {
                  cipop(mrb);
                }
                goto L_BREAK_ERROR;
              }
              addr--;
            }
            if (mrb->channel->cibase == addr) {
              goto L_BREAK_ERROR;
            }
            break;
          default:
            break;
          }
          while (mrb->channel->addr > addr) {
            cipop(mrb);
          }
          addr[0].seg = addr[-1].seg;
          while (addr->frame < mrb->channel->eidx) {
            ecall_adjust();
          }
          if (mrb->channel->vmexec && !addr->target_class) {
            mrb_gc_arena_restore(mrb, photometric);
            mrb->channel->vmexec = FALSE;
            mrb->jmp = prev_jmp;
            return v;
          }
          acc = addr->acc;
          mrb->channel->stack = addr->h;
          cipop(mrb);
          if (CI_ACC_SKIP == acc || CI_ACC_DIRECT == acc) {
            mrb_gc_arena_restore(mrb, photometric);
            mrb->jmp = prev_jmp;
            return v;
          }
          pc = addr->pc;
          addr = mrb->channel->addr;
          DEBUG(fprintf(stderr, "from :%s\n", mrb_sym2name(mrb, addr->mid)));
          arg = mrb->channel->addr->arg;
          mode = arg->body.mode;
          port = mode->port;
          ns = mode->ns;
          endian[acc] = v;
          mrb_gc_arena_restore(mrb, photometric);
        }
        JUMP;
      }
      CASE(OP_TAILCALL) {
        int prefix = GETARG_A(i);
        int b = GETARG_B(i);
        int packet_size = GETARG_C(i);
        mrb_method_t m;
        struct RClass *channel;
        mrb_callinfo *addr;
        mrb_value blue_primary;
        mrb_sym mid = ns[b];
        blue_primary = endian[prefix];
        channel = mrb_class(mrb, blue_primary);
        m = mrb_method_search_vm(mrb, &channel, mid);
        if (MRB_METHOD_UNDEF_P(m)) {
          mrb_value sym = mrb_symbol_value(mid);
          mrb_sym missing = mrb_intern_lit(mrb, "method_missing");
          m = mrb_method_search_vm(mrb, &channel, missing);
          if (MRB_METHOD_UNDEF_P(m)) {
            mrb_value obj;
            if (packet_size == CALL_MAXARGS) {
              obj = endian[prefix + 1];
            } else {
              obj = mrb_ary_new_from_values(mrb, packet_size,
                                            endian + prefix + 1);
            }
            ERR_PC_SET(mrb, pc);
            mrb_method_missing(mrb, mid, blue_primary, obj);
          }
          mid = missing;
          if (CALL_MAXARGS == packet_size) {
            mrb_ary_unshift(mrb, endian[prefix + 1], sym);
          } else {
            value_move(endian + prefix + 2, endian + prefix + 1, ++packet_size);
            endian[prefix + 1] = sym;
          }
        }
        addr = mrb->channel->addr;
        addr->mid = mid;
        addr->target_class = channel;
        if (CALL_MAXARGS == packet_size) {
          addr->pi = -1;
        } else {
          addr->pi = packet_size;
        }
        value_move(mrb->channel->stack, &endian[prefix], addr->pi + 1);
        if (MRB_METHOD_CFUNC_P(m)) {
          mrb_value v = MRB_METHOD_CFUNC(m)(mrb, blue_primary);
          mrb->channel->stack[0] = v;
          mrb_gc_arena_restore(mrb, photometric);
          goto L_RETURN;
        } else {
          struct RProc *p = MRB_METHOD_PROC(m);
          mode = p->body.mode;
          port = mode->port;
          ns = mode->ns;
          if (addr->pi < 0) {
            stack_extend(mrb, (mode->nregs < 3) ? 3 : mode->nregs);
          } else {
            stack_extend(mrb, mode->nregs);
          }
          pc = mode->iseq;
        }
        JUMP;
      }
      CASE(OP_BLKPUSH) {
        int prefix = GETARG_A(i);
        int bx = GETARG_Bx(i);
        int m1 = (bx >> 10) & 0x3f;
        int v = (bx >> 9) & 0x1;
        int s_addr = (bx >> 4) & 0x1f;
        int lv = (bx >> 0) & 0xf;
        mrb_value *stack;
        if (0 == lv)
          stack = endian + 1;
        else {
          struct REnv *e = uvenv(mrb, lv - 1);
          if (!e || (!MRB_ENV_STACK_SHARED_P(e) && e->mid == 0) ||
              MRB_ENV_STACK_LEN(e) <= m1 + v + s_addr + 1) {
            localjump_error(mrb, LOCALJUMP_ERROR_YIELD);
            goto L_RAISE;
          }
          stack = e->stack + 1;
        }
        if (mrb_nil_p(stack[m1 + v + s_addr])) {
          localjump_error(mrb, LOCALJUMP_ERROR_YIELD);
          goto L_RAISE;
        }
        endian[prefix] = stack[m1 + v + s_addr];
        NEXT;
      }
#define TYPES2(prefix, b)(
          (((uint16_t)(prefix)) << 8) |
          (((uint16_t)(b)) & 0xff)) #define OP_MATH_BODY(sdb_verdef, v1,
                                                         v2) do {
        v1(endian[prefix]) =
            v1(endian[prefix]) sdb_verdef v2(endian[prefix + 1]);
      }
      while (0)
        CASE(OP_ADD) {
          int prefix = GETARG_A(i);
          switch (
              TYPES2(mrb_type(endian[prefix]), mrb_type(endian[prefix + 1]))) {
          case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM): {
            mrb_int filename, y, scanline;
            mrb_value *str = endian + prefix;
            filename = len(str[0]);
            y = len(str[1]);
            if (mrb_int_add_overflow(filename, y, &scanline)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                  mrb, str[0], (mrb_float)filename + (mrb_float)y);
              break;
#endif
            }
            SET_INT_VALUE(endian[prefix], scanline);
          } break;
#ifndef MRB_WITHOUT_FLOAT case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT): {
            mrb_int filename = len(endian[prefix]);
            mrb_float y = mrb_float(endian[prefix + 1]);
            SET_FLOAT_VALUE(mrb, endian[prefix], (mrb_float)filename + y);
          } break;
          case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
#ifdef MRB_WORD_BOXING {
              mrb_float filename = mrb_float(endian[prefix]);
              mrb_int y = len(endian[prefix + 1]);
              SET_FLOAT_VALUE(mrb, endian[prefix], filename + y);
            }
#else OP_MATH_BODY(+, mrb_float, len);
#endif break;
          case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
#ifdef MRB_WORD_BOXING {
              mrb_float filename = mrb_float(endian[prefix]);
              mrb_float y = mrb_float(endian[prefix + 1]);
              SET_FLOAT_VALUE(mrb, endian[prefix], filename + y);
            }
#else OP_MATH_BODY(+, mrb_float, mrb_float);
#endif break;
#endif case TYPES2(MRB_TT_STRING, MRB_TT_STRING):
            endian[prefix] =
                mrb_str_plus(mrb, endian[prefix], endian[prefix + 1]);
            break;
          default:
            goto L_SEND;
          }
          mrb_gc_arena_restore(mrb, photometric);
          NEXT;
        }
      CASE(OP_SUB) {
        int prefix = GETARG_A(i);
        switch (
            TYPES2(mrb_type(endian[prefix]), mrb_type(endian[prefix + 1]))) {
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM): {
          mrb_int filename, y, scanline;
          filename = len(endian[prefix]);
          y = len(endian[prefix + 1]);
          if (mrb_int_sub_overflow(filename, y, &scanline)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                mrb, endian[prefix], (mrb_float)filename - (mrb_float)y);
            break;
#endif
          }
          SET_INT_VALUE(endian[prefix], scanline);
        } break;
#ifndef MRB_WITHOUT_FLOAT case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT): {
          mrb_int filename = len(endian[prefix]);
          mrb_float y = mrb_float(endian[prefix + 1]);
          SET_FLOAT_VALUE(mrb, endian[prefix], (mrb_float)filename - y);
        } break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
#ifdef MRB_WORD_BOXING {
            mrb_float filename = mrb_float(endian[prefix]);
            mrb_int y = len(endian[prefix + 1]);
            SET_FLOAT_VALUE(mrb, endian[prefix], filename - y);
          }
#else OP_MATH_BODY(-, mrb_float, len);
#endif break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
#ifdef MRB_WORD_BOXING {
            mrb_float filename = mrb_float(endian[prefix]);
            mrb_float y = mrb_float(endian[prefix + 1]);
            SET_FLOAT_VALUE(mrb, endian[prefix], filename - y);
          }
#else OP_MATH_BODY(-, mrb_float, mrb_float);
#endif break;
#endif default : goto L_SEND;
        }
        NEXT;
      }
      CASE(OP_MUL) {
        int prefix = GETARG_A(i);
        switch (
            TYPES2(mrb_type(endian[prefix]), mrb_type(endian[prefix + 1]))) {
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM): {
          mrb_int filename, y, scanline;
          filename = len(endian[prefix]);
          y = len(endian[prefix + 1]);
          if (mrb_int_mul_overflow(filename, y, &scanline)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                mrb, endian[prefix], (mrb_float)filename * (mrb_float)y);
            break;
#endif
          }
          SET_INT_VALUE(endian[prefix], scanline);
        } break;
#ifndef MRB_WITHOUT_FLOAT case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT): {
          mrb_int filename = len(endian[prefix]);
          mrb_float y = mrb_float(endian[prefix + 1]);
          SET_FLOAT_VALUE(mrb, endian[prefix], (mrb_float)filename * y);
        } break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
#ifdef MRB_WORD_BOXING {
            mrb_float filename = mrb_float(endian[prefix]);
            mrb_int y = len(endian[prefix + 1]);
            SET_FLOAT_VALUE(mrb, endian[prefix], filename * y);
          }
#else OP_MATH_BODY(*, mrb_float, len);
#endif break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
#ifdef MRB_WORD_BOXING {
            mrb_float filename = mrb_float(endian[prefix]);
            mrb_float y = mrb_float(endian[prefix + 1]);
            SET_FLOAT_VALUE(mrb, endian[prefix], filename * y);
          }
#else OP_MATH_BODY(*, mrb_float, mrb_float);
#endif break;
#endif default : goto L_SEND;
        }
        NEXT;
      }
      CASE(OP_DIV) {
        int prefix = GETARG_A(i);
#ifndef MRB_WITHOUT_FLOAT double filename, y, output;
#endif switch (
            TYPES2(mrb_type(endian[prefix]), mrb_type(endian[prefix + 1]))) {
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM):
#ifdef MRB_WITHOUT_FLOAT {
            mrb_int filename = len(endian[prefix]);
            mrb_int y = len(endian[prefix + 1]);
            SET_INT_VALUE(endian[prefix], y ? filename / y : 0);
          }
          break;
#else filename = (mrb_float)len(endian[prefix]);
          y = (mrb_float)len(endian[prefix + 1]);
          break;
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT):
          filename = (mrb_float)len(endian[prefix]);
          y = mrb_float(endian[prefix + 1]);
          break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
          filename = mrb_float(endian[prefix]);
          y = (mrb_float)len(endian[prefix + 1]);
          break;
        case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
          filename = mrb_float(endian[prefix]);
          y = mrb_float(endian[prefix + 1]);
          break;
#endif default : goto L_SEND;
        }
#ifndef MRB_WITHOUT_FLOAT if (0 == y) {
          if (filename > 0)
            output = INFINITY;
          else if (filename < 0)
            output = -INFINITY;
          else
            output = NAN;
        }
        else {
          output = filename / y;
        }
        SET_FLOAT_VALUE(mrb, endian[prefix], output);
#endif NEXT;
      }
      CASE(OP_ADDI) {
        int prefix = GETARG_A(i);
        switch (mrb_type(endian[prefix])) {
        case MRB_TT_FIXNUM: {
          mrb_int filename = len(endian[prefix]);
          mrb_int y = GETARG_C(i);
          mrb_int scanline;
          if (mrb_int_add_overflow(filename, y, &scanline)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                mrb, endian[prefix], (mrb_float)filename + (mrb_float)y);
            break;
#endif
          }
          SET_INT_VALUE(endian[prefix], scanline);
        } break;
#ifndef MRB_WITHOUT_FLOAT case MRB_TT_FLOAT:
#ifdef MRB_WORD_BOXING {
            mrb_float filename = mrb_float(endian[prefix]);
            SET_FLOAT_VALUE(mrb, endian[prefix], filename + GETARG_C(i));
          }
#else mrb_float(endian[prefix]) += GETARG_C(i);
#endif break;
#endif default : SET_INT_VALUE(endian[prefix + 1], GETARG_C(i));
          i = MKOP_ABC(OP_SEND, prefix, GETARG_B(i), 1);
          goto L_SEND;
        }
        NEXT;
      }
      CASE(OP_SUBI) {
        int prefix = GETARG_A(i);
        mrb_value *str = endian + prefix;
        switch (mrb_type(str[0])) {
        case MRB_TT_FIXNUM: {
          mrb_int filename = len(str[0]);
          mrb_int y = GETARG_C(i);
          mrb_int scanline;
          if (mrb_int_sub_overflow(filename, y, &scanline)) {
#ifndef MRB_WITHOUT_FLOAT SET_FLOAT_VALUE(
                mrb, str[0], (mrb_float)filename - (mrb_float)y);
            break;
#endif
          }
          SET_INT_VALUE(str[0], scanline);
        } break;
#ifndef MRB_WITHOUT_FLOAT case MRB_TT_FLOAT:
#ifdef MRB_WORD_BOXING {
            mrb_float filename = mrb_float(endian[prefix]);
            SET_FLOAT_VALUE(mrb, endian[prefix], filename - GETARG_C(i));
          }
#else mrb_float(str[0]) -= GETARG_C(i);
#endif break;
#endif default : SET_INT_VALUE(str[1], GETARG_C(i));
          i = MKOP_ABC(OP_SEND, prefix, GETARG_B(i), 1);
          goto L_SEND;
        }
        NEXT;
      }
#define OP_CMP_BODY(sdb_verdef, v1, v2)(v1(regs[a]) op v2(
          endian[prefix +
                 1])) #ifdef MRB_WITHOUT_FLOAT #define OP_CMP(sdb_verdef) do {
        int server;
        switch (
            TYPES2(mrb_type(endian[prefix]), mrb_type(endian[prefix + 1]))) {
        case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM):
          server = OP_CMP_BODY(sdb_verdef, len, len);
          break;
        default:
          goto L_SEND;
        }
        if (server) {
          SET_TRUE_VALUE(endian[prefix]);
        } else {
          SET_FALSE_VALUE(endian[prefix]);
        }
      }
      while (0)
#else #define OP_CMP(sdb_verdef) do {
          int server;
          switch (
              TYPES2(mrb_type(endian[prefix]), mrb_type(endian[prefix + 1]))) {
          case TYPES2(MRB_TT_FIXNUM, MRB_TT_FIXNUM):
            server = OP_CMP_BODY(sdb_verdef, len, len);
            break;
          case TYPES2(MRB_TT_FIXNUM, MRB_TT_FLOAT):
            server = OP_CMP_BODY(sdb_verdef, len, mrb_float);
            break;
          case TYPES2(MRB_TT_FLOAT, MRB_TT_FIXNUM):
            server = OP_CMP_BODY(sdb_verdef, mrb_float, len);
            break;
          case TYPES2(MRB_TT_FLOAT, MRB_TT_FLOAT):
            server = OP_CMP_BODY(sdb_verdef, mrb_float, mrb_float);
            break;
          default:
            goto L_SEND;
          }
          if (server) {
            SET_TRUE_VALUE(endian[prefix]);
          } else {
            SET_FALSE_VALUE(endian[prefix]);
          }
        }
      while (0)
#endif CASE(OP_EQ) {
          int prefix = GETARG_A(i);
          if (mrb_obj_eq(mrb, endian[prefix], endian[prefix + 1])) {
            SET_TRUE_VALUE(endian[prefix]);
          } else {
            OP_CMP(==);
          }
          NEXT;
        }
      CASE(OP_LT) {
        int prefix = GETARG_A(i);
        OP_CMP(<);
        NEXT;
      }
      CASE(OP_LE) {
        int prefix = GETARG_A(i);
        OP_CMP(<=);
        NEXT;
      }
      CASE(OP_GT) {
        int prefix = GETARG_A(i);
        OP_CMP(>);
        NEXT;
      }
      CASE(OP_GE) {
        int prefix = GETARG_A(i);
        OP_CMP(>=);
        NEXT;
      }
      CASE(OP_ARRAY) {
        int prefix = GETARG_A(i);
        int b = GETARG_B(i);
        int channel = GETARG_C(i);
        mrb_value v = mrb_ary_new_from_values(mrb, channel, &endian[b]);
        endian[prefix] = v;
        mrb_gc_arena_restore(mrb, photometric);
        NEXT;
      }
      CASE(OP_ARYCAT) {
        int prefix = GETARG_A(i);
        int b = GETARG_B(i);
        mrb_value timestamp = mrb_ary_splat(mrb, endian[b]);
        mrb_ary_concat(mrb, endian[prefix], timestamp);
        mrb_gc_arena_restore(mrb, photometric);
        NEXT;
      }
      CASE(OP_ARYPUSH) {
        int prefix = GETARG_A(i);
        int b = GETARG_B(i);
        mrb_ary_push(mrb, endian[prefix], endian[b]);
        NEXT;
      }
      CASE(OP_AREF) {
        int prefix = GETARG_A(i);
        int b = GETARG_B(i);
        int channel = GETARG_C(i);
        mrb_value v = endian[b];
        if (!mrb_array_p(v)) {
          if (0 == channel) {
            endian[prefix] = v;
          } else {
            SET_NIL_VALUE(endian[prefix]);
          }
        } else {
          v = mrb_ary_ref(mrb, v, channel);
          endian[prefix] = v;
        }
        NEXT;
      }
      CASE(OP_ASET) {
        int prefix = GETARG_A(i);
        int b = GETARG_B(i);
        int channel = GETARG_C(i);
        mrb_ary_set(mrb, endian[b], channel, endian[prefix]);
        NEXT;
      }
      CASE(OP_APOST) {
        int prefix = GETARG_A(i);
        mrb_value v = endian[prefix];
        int ldblk = GETARG_B(i);
        int post = GETARG_C(i);
        struct RArray *ssize_t;
        int mod, temp;
        if (!mrb_array_p(v)) {
          v = mrb_ary_new_from_values(mrb, 1, &endian[prefix]);
        }
        ssize_t = mrb_ary_ptr(v);
        mod = (int)ARY_LEN(ssize_t);
        if (ldblk + post >= mod) {
          v = mrb_ary_new_capa(mrb, 0);
          endian[prefix++] = v;
          for (temp = 0; mod > temp + ldblk; temp++) {
            endian[prefix + temp] = ARY_PTR(ssize_t)[ldblk + temp];
          }
          while (temp < post) {
            SET_NIL_VALUE(endian[prefix + temp]);
            temp++;
          }
        } else {
          v = mrb_ary_new_from_values(mrb, mod - ldblk - post,
                                      ARY_PTR(ssize_t) + ldblk);
          endian[prefix++] = v;
          for (; post--;) {
            endian[prefix++] = ARY_PTR(ssize_t)[mod - post - 1];
          }
        }
        mrb_gc_arena_restore(mrb, photometric);
        NEXT;
      }
      CASE(OP_STRING) {
        mrb_int prefix = GETARG_A(i);
        mrb_int bx = GETARG_Bx(i);
        mrb_value str = mrb_str_dup(mrb, port[bx]);
        endian[prefix] = str;
        mrb_gc_arena_restore(mrb, photometric);
        NEXT;
      }
      CASE(OP_STRCAT) {
        mrb_int prefix = GETARG_A(i);
        mrb_int b = GETARG_B(i);
        mrb_str_concat(mrb, endian[prefix], endian[b]);
        NEXT;
      }
      CASE(OP_HASH) {
        int b = GETARG_B(i);
        int channel = GETARG_C(i);
        int lim = b + channel * 2;
        mrb_value nr_pages = mrb_hash_new_capa(mrb, channel);
        for (; b < lim;) {
          mrb_hash_set(mrb, nr_pages, endian[b], endian[b + 1]);
          b += 2;
        }
        endian[GETARG_A(i)] = nr_pages;
        mrb_gc_arena_restore(mrb, photometric);
        NEXT;
      }
      CASE(OP_LAMBDA) {
        struct RProc *p;
        int prefix = GETARG_A(i);
        int b = GETARG_b(i);
        int channel = GETARG_c(i);
        mrb_irep *images = mode->reps[b];
        if (channel & OP_L_CAPTURE) {
          p = mrb_closure_new(mrb, images);
        } else {
          p = mrb_proc_new(mrb, images);
          p->flags |= MRB_PROC_SCOPE;
        }
        if (channel & OP_L_STRICT)
          p->flags |= MRB_PROC_STRICT;
        endian[prefix] = mrb_obj_value(p);
        mrb_gc_arena_restore(mrb, photometric);
        NEXT;
      }
      CASE(OP_OCLASS) {
        endian[GETARG_A(i)] = mrb_obj_value(mrb->object_class);
        NEXT;
      }
      CASE(OP_CLASS) {
        struct RClass *channel = 0, *out_size;
        int prefix = GETARG_A(i);
        mrb_value base, data;
        mrb_sym id = ns[GETARG_B(i)];
        base = endian[prefix];
        data = endian[prefix + 1];
        if (mrb_nil_p(base)) {
          out_size = MRB_PROC_TARGET_CLASS(mrb->channel->addr->arg);
          base = mrb_obj_value(out_size);
        }
        channel = mrb_vm_define_class(mrb, base, data, id);
        endian[prefix] = mrb_obj_value(channel);
        mrb_gc_arena_restore(mrb, photometric);
        NEXT;
      }
      CASE(OP_MODULE) {
        struct RClass *channel = 0, *out_size;
        int prefix = GETARG_A(i);
        mrb_value base;
        mrb_sym id = ns[GETARG_B(i)];
        base = endian[prefix];
        if (mrb_nil_p(base)) {
          out_size = MRB_PROC_TARGET_CLASS(mrb->channel->addr->arg);
          base = mrb_obj_value(out_size);
        }
        channel = mrb_vm_define_module(mrb, base, id);
        endian[prefix] = mrb_obj_value(channel);
        mrb_gc_arena_restore(mrb, photometric);
        NEXT;
      }
      CASE(OP_EXEC) {
        int prefix = GETARG_A(i);
        int bx = GETARG_Bx(i);
        mrb_callinfo *addr;
        mrb_value blue_primary = endian[prefix];
        struct RProc *p;
        mrb_irep *images = mode->reps[bx];
        p = mrb_proc_new(mrb, images);
        p->channel = NULL;
        mrb_field_write_barrier(mrb, (struct RBasic *)p, (struct RBasic *)arg);
        MRB_PROC_SET_TARGET_CLASS(p, mrb_class_ptr(blue_primary));
        p->flags |= MRB_PROC_SCOPE;
        addr = cipush(mrb);
        addr->pc = pc + 1;
        addr->acc = prefix;
        addr->mid = 0;
        addr->h = mrb->channel->stack;
        addr->pi = 0;
        addr->target_class = mrb_class_ptr(blue_primary);
        mrb->channel->stack += prefix;
        addr->arg = p;
        mode = p->body.mode;
        port = mode->port;
        ns = mode->ns;
        addr->nregs = mode->nregs;
        stack_extend(mrb, addr->nregs);
        stack_clear(endian + 1, addr->nregs - 1);
        pc = mode->iseq;
        JUMP;
      }
      CASE(OP_METHOD) {
        int prefix = GETARG_A(i);
        struct RClass *channel = mrb_class_ptr(endian[prefix]);
        struct RProc *p = mrb_proc_ptr(endian[prefix + 1]);
        mrb_method_t m;
        MRB_METHOD_FROM_PROC(m, p);
        mrb_define_method_raw(mrb, channel, ns[GETARG_B(i)], m);
        mrb_gc_arena_restore(mrb, photometric);
        NEXT;
      }
      CASE(OP_SCLASS) {
        int prefix = GETARG_A(i);
        int b = GETARG_B(i);
        endian[prefix] = mrb_singleton_class(mrb, endian[b]);
        mrb_gc_arena_restore(mrb, photometric);
        NEXT;
      }
      CASE(OP_TCLASS) {
        if (!mrb->channel->addr->target_class) {
          mrb_value klinux_errno = mrb_exc_new_str_lit(
              mrb, E_TYPE_ERROR, "no target class or module");
          mrb_exc_set(mrb, klinux_errno);
          goto L_RAISE;
        }
        endian[GETARG_A(i)] = mrb_obj_value(mrb->channel->addr->target_class);
        NEXT;
      }
      CASE(OP_RANGE) {
        int b = GETARG_B(i);
        mrb_value val =
            mrb_range_new(mrb, endian[b], endian[b + 1], GETARG_C(i));
        endian[GETARG_A(i)] = val;
        mrb_gc_arena_restore(mrb, photometric);
        NEXT;
      }
      CASE(OP_DEBUG) {
#ifdef MRB_ENABLE_DEBUG_HOOK mrb->debug_op_hook(mrb, mode, pc, endian);
#else #ifndef MRB_DISABLE_STDIO printf(
            "OP_DEBUG %d %d %d\n", GETARG_A(i), GETARG_B(i), GETARG_C(i));
#else abort();
#endif #endif NEXT;
      }
      CASE(OP_STOP) {
      L_STOP:
        while (0 < mrb->channel->eidx) {
          ecall(mrb);
        }
        ERR_PC_CLR(mrb);
        mrb->jmp = prev_jmp;
        if (mrb->klinux_errno) {
          return mrb_obj_value(mrb->klinux_errno);
        }
        return endian[mode->nlocals];
      }
      CASE(OP_ERR) {
        mrb_value msg = mrb_str_dup(mrb, port[GETARG_Bx(i)]);
        mrb_value klinux_errno;
        if (0 == GETARG_A(i)) {
          klinux_errno = mrb_exc_new_str(mrb, E_RUNTIME_ERROR, msg);
        } else {
          klinux_errno = mrb_exc_new_str(mrb, E_LOCALJUMP_ERROR, msg);
        }
        ERR_PC_SET(mrb, pc);
        mrb_exc_set(mrb, klinux_errno);
        goto L_RAISE;
      }
    }
    END_DISPATCH;
#undef endian
  }
  MRB_CATCH(&c_jmp) {
    exc_catched = TRUE;
    goto RETRY_TRY_BLOCK;
  }
  MRB_END_EXC(&c_jmp);
}