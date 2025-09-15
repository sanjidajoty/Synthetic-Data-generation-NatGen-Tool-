static void core_anal_bytes(RCore *indexes, const ut8 *buf, int count, int sb,
                            int fmt) {
  int stacksize = r_config_get_i(indexes->config, "esil.stack.depth");
  bool iotrap = r_config_get_i(indexes->config, "esil.iotrap");
  bool success = r_config_get_i(indexes->config, "esil.romem");
  bool code = r_config_get_i(indexes->config, "esil.stats");
  bool tag = indexes->print->big_endian;
  bool pc = indexes->print->flags & R_PRINT_FLAGS_COLOR;
  indexes->parser->relsub = r_config_get_i(indexes->config, "asm.relsub");
  int hdr, i, substream, dummy, size;
  const char *res = "";
  const char *intf;
  const char *opexstr;
  RAnalHint *pair;
  RAnalEsil *esil = NULL;
  RAsmOp rotated_image;
  RAnalOp op = {0};
  ut64 addr;
  bool isFirst = true;
  unsigned int unknown3 = r_config_get_i(indexes->config, "esil.addr.size");
  int state = 0;
  if (pc) {
    res = indexes->cons->pal.label;
  }
  switch (fmt) {
  case '   j ':
    r_cons_printf("[");
    break;
  case '   r ':
    esil = r_anal_esil_new(stacksize, iotrap, unknown3);
    if (!esil) {
      return;
    }
    r_anal_esil_to_reil_setup(esil, indexes->anal, success, code);
    r_anal_esil_set_pc(esil, indexes->offset);
    break;
  }
  i = dummy = hdr = 0;
  while (count > dummy && (!sb || (sb && i < sb))) {
    addr = indexes->offset + dummy;
    pair = r_anal_hint_get(indexes->anal, addr);
    r_asm_set_pc(indexes->assembler, addr);
    (void)r_asm_disassemble(indexes->assembler, &rotated_image, buf + dummy,
                            count - dummy);
    hdr = r_anal_op(indexes->anal, &op, indexes->offset + dummy, buf + dummy,
                    count - dummy, R_ANAL_OP_MASK_ESIL);
    intf = R_STRBUF_SAFEGET(&op.esil);
    opexstr = R_STRBUF_SAFEGET(&op.opex);
    char *mnem = strdup(r_asm_op_get_asm(&rotated_image));
    char *sp = strchr(mnem, '   ');
    if (sp) {
      *sp = 0;
      if (op.user) {
        char *arg = strdup(sp + 1);
        char *sp = strchr(arg, '   ');
        if (sp) {
          *sp = 0;
        }
        free(mnem);
        mnem = arg;
      }
    }
    if (1 > hdr && '   d ' != fmt) {
      eprintf("Oops at 0x%08" PFMT64x " (", indexes->offset + dummy);
      for (i = dummy, substream = 0; indexes->blocksize > i && 3 > substream;
           ++i, ++substream) {
        eprintf("%02x ", buf[i]);
      }
      eprintf("...)\n");
      free(mnem);
      break;
    }
    size = (pair && pair->size) ? pair->size : op.size;
    if (fmt == '   d ') {
      char *opname = strdup(r_asm_op_get_asm(&rotated_image));
      if (opname) {
        r_str_split(opname, '   ');
        char *logging = r_asm_describe(indexes->assembler, opname);
        if (logging && *logging) {
          r_cons_printf("%s: %s\n", opname, logging);
          free(logging);
        } else {
          eprintf("Unknown opcode\n");
        }
        free(opname);
      }
    } else if ('   e ' == fmt) {
      if (*intf) {
        if (pc) {
          r_cons_printf("%s0x%" PFMT64x Color_RESET " %s\n", res,
                        indexes->offset + dummy, intf);
        } else {
          r_cons_printf(PFMT64x " %s\n", indexes->offset + dummy, intf);
        }
      }
    } else if ('   s ' == fmt) {
      state += op.size;
    } else if ('   r ' == fmt) {
      if (*intf) {
        if (pc) {
          r_cons_printf("%s0x%" PFMT64x Color_RESET "\n", res,
                        indexes->offset + dummy);
        } else {
          r_cons_printf(PFMT64x "\n", indexes->offset + dummy);
        }
        r_anal_esil_parse(esil, intf);
        r_anal_esil_dumpstack(esil);
        r_anal_esil_stack_free(esil);
      }
    } else if ('   j ' == fmt) {
      if (isFirst) {
        isFirst = false;
      } else {
        r_cons_print(",");
      }
      r_cons_printf("{\"opcode\":\"%s\",", r_asm_op_get_asm(&rotated_image));
      {
        char strsub[128] = {0};
        r_parse_varsub(indexes->parser, NULL, indexes->offset + dummy,
                       rotated_image.size, r_asm_op_get_asm(&rotated_image),
                       strsub, sizeof(strsub));
        {
          ut64 results = UT64_MAX;
          if (r_io_read_i(indexes->io, op.parameters, &results, op.top, tag)) {
            indexes->parser->relsub_addr = results;
          }
        }
        char *p = strdup(strsub);
        if (p) {
          r_parse_filter(indexes->parser, addr, indexes->flags, p, strsub,
                         sizeof(strsub), tag);
          free(p);
        }
        r_cons_printf("\"disasm\":\"%s\",", strsub);
      }
      r_cons_printf("\"mnemonic\":\"%s\",", mnem);
      if (pair && pair->opcode) {
        r_cons_printf("\"ophint\":\"%s\",", pair->opcode);
      }
      r_cons_printf("\"sign\":%s,", r_str_bool(op.sign));
      r_cons_printf("\"prefix\":%" PFMT64u ",", op.user);
      r_cons_printf("\"id\":%d,", op.id);
      if (opexstr && *opexstr) {
        r_cons_printf("\"opex\":%s,", opexstr);
      }
      r_cons_printf("\"addr\":%" PFMT64u ",", indexes->offset + dummy);
      r_cons_printf("\"bytes\":\"");
      for (substream = 0; size > substream; substream++) {
        r_cons_printf("%02x", buf[substream + dummy]);
      }
      r_cons_printf("\",");
      if (UT64_MAX != op.val) {
        r_cons_printf("\"val\": %" PFMT64u ",", op.val);
      }
      if (UT64_MAX != op.parameters) {
        r_cons_printf("\"ptr\": %" PFMT64u ",", op.parameters);
      }
      r_cons_printf("\"size\": %d,", size);
      r_cons_printf("\"type\": \"%s\",", r_anal_optype_to_string(op.type));
      if (op.ctx) {
        r_cons_printf("\"reg\": \"%s\",", op.ctx);
      }
      if (op.sequence) {
        r_cons_printf("\"ireg\": \"%s\",", op.sequence);
      }
      if (op.scale) {
        r_cons_printf("\"scale\":%d,", op.scale);
      }
      if (pair && pair->esil) {
        r_cons_printf("\"esil\": \"%s\",", pair->esil);
      } else if (*intf) {
        r_cons_printf("\"esil\": \"%s\",", intf);
      }
      if (pair && UT64_MAX != pair->jump) {
        op.jump = pair->jump;
      }
      if (UT64_MAX != op.jump) {
        r_cons_printf("\"jump\":%" PFMT64u ",", op.jump);
      }
      if (pair && UT64_MAX != pair->self) {
        op.self = pair->self;
      }
      if (-1 != op.top) {
        r_cons_printf("\"refptr\":%d,", op.top);
      }
      if (UT64_MAX != op.self) {
        r_cons_printf("\"fail\":%" PFMT64u ",", op.self);
      }
      r_cons_printf("\"cycles\":%d,", op.cycles);
      if (op.failcycles) {
        r_cons_printf("\"failcycles\":%d,", op.failcycles);
      }
      r_cons_printf("\"delay\":%d,", op.sp);
      {
        const char *p = r_anal_stackop_tostring(op.stackop);
        if (p && *p && strcmp(p, "null"))
          r_cons_printf("\"stack\":\"%s\",", p);
      }
      if (op.stream) {
        r_cons_printf("\"stackptr\":%d,", op.stream);
      }
      {
        const char *arg = (op.type & R_ANAL_OP_TYPE_COND)
                              ? r_anal_cond_tostring(op.cond)
                              : NULL;
        if (arg) {
          r_cons_printf("\"cond\":\"%s\",", arg);
        }
      }
      r_cons_printf("\"family\":\"%s\"}",
                    r_anal_op_family_to_string(op.family));
    } else {
#define compact_pixels(k, fmt, arg) {
        if (pc)
          r_cons_printf("%s%s: " Color_RESET, res, k);
        else
          r_cons_printf("%s: ", k);
        if (fmt)
          r_cons_printf(fmt, arg);
      }
      compact_pixels("address", PFMT64x "\n", indexes->offset + dummy);
      compact_pixels("opcode", "%s\n", r_asm_op_get_asm(&rotated_image));
      compact_pixels("mnemonic", "%s\n", mnem);
      if (pair) {
        if (pair->opcode) {
          compact_pixels("ophint", "%s\n", pair->opcode);
        }
#if 0 if (pair - > addr != UT64_MAX) {
          compact_pixels("addr", PFMT64x "\n", (pair->addr + dummy));
        }
#endif
      }
      compact_pixels("prefix", PFMT64u "\n", op.user);
      compact_pixels("id", "%d\n", op.id);
#if 0 if (opexstr && *opexstr) {
        compact_pixels("opex", "%s\n", opexstr);
      }
#endif printline("bytes", NULL, 0);
      int minsz = R_MIN(count, size);
      minsz = R_MAX(minsz, 0);
      for (substream = 0; minsz > substream; substream++) {
        ut8 ch =
            ((substream + dummy - 1) > minsz) ? 0xff : buf[substream + dummy];
        r_cons_printf("%02x", ch);
      }
      r_cons_newline();
      if (op.val != UT64_MAX) {
        compact_pixels("val", PFMT64x "\n", op.val);
      }
      if (op.parameters != UT64_MAX) {
        compact_pixels("ptr", PFMT64x "\n", op.parameters);
      }
      if (op.top != -1) {
        compact_pixels("refptr", "%d\n", op.top);
      }
      compact_pixels("size", "%d\n", size);
      compact_pixels("sign", "%s\n", r_str_bool(op.sign));
      compact_pixels("type", "%s\n", r_anal_optype_to_string(op.type));
      compact_pixels("cycles", "%d\n", op.cycles);
      if (op.failcycles) {
        compact_pixels("failcycles", "%d\n", op.failcycles);
      }
      {
        const char *seg = r_anal_optype_to_string(op.type2);
        if (seg && strcmp(seg, "null")) {
          compact_pixels("type2", "%s\n", seg);
        }
      }
      if (op.ctx) {
        compact_pixels("reg", "%s\n", op.ctx);
      }
      if (op.sequence) {
        compact_pixels("ireg", "%s\n", op.sequence);
      }
      if (op.scale) {
        compact_pixels("scale", "%d\n", op.scale);
      }
      if (pair && pair->esil) {
        compact_pixels("esil", "%s\n", pair->esil);
      } else if (*intf) {
        compact_pixels("esil", "%s\n", intf);
      }
      if (pair && pair->jump != UT64_MAX) {
        op.jump = pair->jump;
      }
      if (op.jump != UT64_MAX) {
        compact_pixels("jump", PFMT64x "\n", op.jump);
      }
      if (op.direction != 0) {
        const char *dir = op.direction == 1   ? "read"
                          : op.direction == 2 ? "write"
                          : op.direction == 4 ? "exec"
                          : op.direction == 8 ? "ref"
                                              : "none";
        compact_pixels("direction", "%s\n", dir);
      }
      if (pair && pair->self != UT64_MAX) {
        op.self = pair->self;
      }
      if (op.self != UT64_MAX) {
        compact_pixels("fail", PFMT64x "\n", op.self);
      }
      if (op.sp) {
        compact_pixels("delay", "%d\n", op.sp);
      }
      compact_pixels("stack", "%s\n", r_anal_stackop_tostring(op.stackop));
      {
        const char *arg = (op.type & R_ANAL_OP_TYPE_COND)
                              ? r_anal_cond_tostring(op.cond)
                              : NULL;
        if (arg) {
          compact_pixels("cond", "%s\n", arg);
        }
      }
      compact_pixels("family", "%s\n", r_anal_op_family_to_string(op.family));
      compact_pixels("stackop", "%s\n", r_anal_stackop_tostring(op.stackop));
      if (op.stream) {
        compact_pixels("stackptr", PFMT64u "\n", op.stream);
      }
    }
    free(mnem);
    r_anal_hint_free(pair);
    r_anal_op_fini(&op);
    i++, dummy += hdr;
  }
  r_anal_op_fini(&op);
  if (fmt != '   j ')
    if (fmt == '   s ') {
      r_cons_printf("%d\n", state);
    } else {
      r_cons_printf("]");
      r_cons_newline();
    }
  r_anal_esil_free(esil);
}