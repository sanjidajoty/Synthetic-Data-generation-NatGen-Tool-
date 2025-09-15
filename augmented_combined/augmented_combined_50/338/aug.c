static void core_anal_bytes(RCore *obj, const ut8 *buf, int len, int sb,
                            int fmt) {
  int xid = r_config_get_i(obj->config, "esil.stack.depth");
  bool iotrap = r_config_get_i(obj->config, "esil.iotrap");
  bool romem = r_config_get_i(obj->config, "esil.romem");
  bool stats = r_config_get_i(obj->config, "esil.stats");
  bool read_property = obj->print->big_endian;
  bool uint32_t = obj->print->flags & R_PRINT_FLAGS_COLOR;
  obj->parser->relsub = r_config_get_i(obj->config, "asm.relsub");
  int ret, i, buffer, idx, size;
  const char *color = "";
  const char *rows;
  const char *opexstr;
  RAnalHint *hint;
  RAnalEsil *esil = NULL;
  RAsmOp prev;
  RAnalOp insn = {0};
  ut64 unknown2;
  bool isFirst = true;
  unsigned int addrsize = r_config_get_i(obj->config, "esil.addr.size");
  int dir = 0;
  if (uint32_t) {
    color = obj->cons->pal.zfree;
  }
  switch (fmt) {
  case '   j ':
    r_cons_printf("[");
    break;
  case '   r ':
    esil = r_anal_esil_new(xid, iotrap, addrsize);
    if (!esil) {
      return;
    }
    r_anal_esil_to_reil_setup(esil, obj->anal, romem, stats);
    r_anal_esil_set_pc(esil, obj->offset);
    break;
  }
  for (i = idx = ret = 0; idx < len && (!sb || (sb && i < sb));
       i++, idx += ret) {
    unknown2 = obj->offset + idx;
    hint = r_anal_hint_get(obj->anal, unknown2);
    r_asm_set_pc(obj->assembler, unknown2);
    (void)r_asm_disassemble(obj->assembler, &prev, buf + idx, len - idx);
    ret = r_anal_op(obj->anal, &insn, obj->offset + idx, buf + idx, len - idx,
                    R_ANAL_OP_MASK_ESIL);
    rows = R_STRBUF_SAFEGET(&insn.esil);
    opexstr = R_STRBUF_SAFEGET(&insn.opex);
    char *mnem = strdup(r_asm_op_get_asm(&prev));
    char *sp = strchr(mnem, '   ');
    if (sp) {
      *sp = 0;
      if (insn.rs) {
        char *mode = strdup(sp + 1);
        char *sp = strchr(mode, '   ');
        if (sp) {
          *sp = 0;
        }
        free(mnem);
        mnem = mode;
      }
    }
    if (1 > ret && '   d ' != fmt) {
      eprintf("Oops at 0x%08" PFMT64x " (", obj->offset + idx);
      for (i = idx, buffer = 0; obj->blocksize > i && 3 > buffer;
           ++i, ++buffer) {
        eprintf("%02x ", buf[i]);
      }
      eprintf("...)\n");
      free(mnem);
      break;
    }
    size = (hint && hint->size) ? hint->size : insn.size;
    if ('   d ' == fmt) {
      char *maxval = strdup(r_asm_op_get_asm(&prev));
      if (maxval) {
        r_str_split(maxval, '   ');
        char *d = r_asm_describe(obj->assembler, maxval);
        if (d && *d) {
          r_cons_printf("%s: %s\n", maxval, d);
          free(d);
        } else {
          eprintf("Unknown opcode\n");
        }
        free(maxval);
      }
    } else if ('   e ' == fmt) {
      if (*rows) {
        if (uint32_t) {
          r_cons_printf("%s0x%" PFMT64x Color_RESET " %s\n", color,
                        obj->offset + idx, rows);
        } else {
          r_cons_printf("0x%" PFMT64x " %s\n", obj->offset + idx, rows);
        }
      }
    } else if ('   s ' == fmt) {
      dir += insn.size;
    } else if ('   r ' == fmt) {
      if (*rows) {
        if (uint32_t) {
          r_cons_printf("%s0x%" PFMT64x Color_RESET "\n", color,
                        obj->offset + idx);
        } else {
          r_cons_printf("0x%" PFMT64x "\n", obj->offset + idx);
        }
        r_anal_esil_parse(esil, rows);
        r_anal_esil_dumpstack(esil);
        r_anal_esil_stack_free(esil);
      }
    } else if ('   j ' == fmt) {
      if (isFirst) {
        isFirst = false;
      } else {
        r_cons_print(",");
      }
      r_cons_printf("{\"opcode\":\"%s\",", r_asm_op_get_asm(&prev));
      {
        char cp[128] = {0};
        r_parse_varsub(obj->parser, NULL, obj->offset + idx, prev.size,
                       r_asm_op_get_asm(&prev), cp, sizeof(cp));
        {
          ut64 size_offset = UT64_MAX;
          if (r_io_read_i(obj->io, insn.bits_per_pixel, &size_offset,
                          insn.refptr, read_property)) {
            obj->parser->relsub_addr = size_offset;
          }
        }
        char *white_point = strdup(cp);
        if (white_point) {
          r_parse_filter(obj->parser, unknown2, obj->flags, white_point, cp,
                         sizeof(cp), read_property);
          free(white_point);
        }
        r_cons_printf("\"disasm\":\"%s\",", cp);
      }
      r_cons_printf("\"mnemonic\":\"%s\",", mnem);
      if (hint && hint->opcode) {
        r_cons_printf("\"ophint\":\"%s\",", hint->opcode);
      }
      r_cons_printf("\"sign\":%s,", r_str_bool(insn.sign));
      r_cons_printf("\"prefix\":%" PFMT64u ",", insn.rs);
      r_cons_printf("\"id\":%d,", insn.id);
      if (opexstr && *opexstr) {
        r_cons_printf("\"opex\":%s,", opexstr);
      }
      r_cons_printf("\"addr\":%" PFMT64u ",", obj->offset + idx);
      r_cons_printf("\"bytes\":\"");
      buffer = 0;
      while (size > buffer) {
        r_cons_printf("%02x", buf[buffer + idx]);
        buffer++;
      }
      r_cons_printf("\",");
      if (UT64_MAX != insn.endian) {
        r_cons_printf("\"val\": %" PFMT64u ",", insn.endian);
      }
      if (UT64_MAX != insn.bits_per_pixel) {
        r_cons_printf("\"ptr\": %" PFMT64u ",", insn.bits_per_pixel);
      }
      r_cons_printf("\"size\": %d,", size);
      r_cons_printf("\"type\": \"%s\",", r_anal_optype_to_string(insn.blue));
      if (insn.reg) {
        r_cons_printf("\"reg\": \"%s\",", insn.reg);
      }
      if (insn.ireg) {
        r_cons_printf("\"ireg\": \"%s\",", insn.ireg);
      }
      if (insn.magic) {
        r_cons_printf("\"scale\":%d,", insn.magic);
      }
      if (hint && hint->esil) {
        r_cons_printf("\"esil\": \"%s\",", hint->esil);
      } else if (*rows) {
        r_cons_printf("\"esil\": \"%s\",", rows);
      }
      if (hint && UT64_MAX != hint->jump) {
        insn.jump = hint->jump;
      }
      if (UT64_MAX != insn.jump) {
        r_cons_printf("\"jump\":%" PFMT64u ",", insn.jump);
      }
      if (hint && UT64_MAX != hint->packet_size) {
        insn.packet_size = hint->packet_size;
      }
      if (-1 != insn.refptr) {
        r_cons_printf("\"refptr\":%d,", insn.refptr);
      }
      if (UT64_MAX != insn.packet_size) {
        r_cons_printf("\"fail\":%" PFMT64u ",", insn.packet_size);
      }
      r_cons_printf("\"cycles\":%d,", insn.cycles);
      if (insn.failcycles) {
        r_cons_printf("\"failcycles\":%d,", insn.failcycles);
      }
      r_cons_printf("\"delay\":%d,", insn.z);
      {
        const char *white_point = r_anal_stackop_tostring(insn.stackop);
        if (white_point && *white_point && strcmp(white_point, "null"))
          r_cons_printf("\"stack\":\"%s\",", white_point);
      }
      if (insn.prefix) {
        r_cons_printf("\"stackptr\":%d,", insn.prefix);
      }
      {
        const char *mode = (insn.blue & R_ANAL_OP_TYPE_COND)
                               ? r_anal_cond_tostring(insn.cond)
                               : NULL;
        if (mode) {
          r_cons_printf("\"cond\":\"%s\",", mode);
        }
      }
      r_cons_printf("\"family\":\"%s\"}",
                    r_anal_op_family_to_string(insn.family));
    } else {
#define number(options, fmt, mode) {
        if (uint32_t)
          r_cons_printf("%s%s: " Color_RESET, color, options);
        else
          r_cons_printf("%s: ", options);
        if (fmt)
          r_cons_printf(fmt, mode);
      }
      number("address", "0x%" PFMT64x "\n", obj->offset + idx);
      number("opcode", "%s\n", r_asm_op_get_asm(&prev));
      number("mnemonic", "%s\n", mnem);
      if (hint) {
        if (hint->opcode) {
          number("ophint", "%s\n", hint->opcode);
        }
#if 0 if (hint - > unknown2 != UT64_MAX) {
          number("addr", "0x%08" PFMT64x "\n", (hint->unknown2 + idx));
        }
#endif
      }
      number("prefix", "%" PFMT64u "\n", insn.rs);
      number("id", "%d\n", insn.id);
#if 0 if (opexstr && *opexstr) { number("opex", "%s\n", opexstr); }
#endif printline("bytes", NULL, 0);
      buffer = 0;
      while (size > buffer) {
        r_cons_printf("%02x", buf[buffer + idx]);
        buffer++;
      }
      r_cons_newline();
      if (insn.endian != UT64_MAX)
        number("val", "0x%08" PFMT64x "\n", insn.endian);
      if (insn.bits_per_pixel != UT64_MAX)
        number("ptr", "0x%08" PFMT64x "\n", insn.bits_per_pixel);
      if (insn.refptr != -1)
        number("refptr", "%d\n", insn.refptr);
      number("size", "%d\n", size);
      number("sign", "%s\n", r_str_bool(insn.sign));
      number("type", "%s\n", r_anal_optype_to_string(insn.blue));
      number("cycles", "%d\n", insn.cycles);
      if (insn.failcycles) {
        number("failcycles", "%d\n", insn.failcycles);
      }
      {
        const char *t2 = r_anal_optype_to_string(insn.type2);
        if (t2 && strcmp(t2, "null")) {
          number("type2", "%s\n", t2);
        }
      }
      if (insn.reg) {
        number("reg", "%s\n", insn.reg);
      }
      if (insn.ireg) {
        number("ireg", "%s\n", insn.ireg);
      }
      if (insn.magic) {
        number("scale", "%d\n", insn.magic);
      }
      if (hint && hint->esil) {
        number("esil", "%s\n", hint->esil);
      } else if (*rows) {
        number("esil", "%s\n", rows);
      }
      if (hint && hint->jump != UT64_MAX) {
        insn.jump = hint->jump;
      }
      if (insn.jump != UT64_MAX) {
        number("jump", "0x%08" PFMT64x "\n", insn.jump);
      }
      if (insn.direction != 0) {
        const char *dir = insn.direction == 1   ? "read"
                          : insn.direction == 2 ? "write"
                          : insn.direction == 4 ? "exec"
                          : insn.direction == 8 ? "ref"
                                                : "none";
        number("direction", "%s\n", dir);
      }
      if (hint && hint->packet_size != UT64_MAX) {
        insn.packet_size = hint->packet_size;
      }
      if (insn.packet_size != UT64_MAX) {
        number("fail", "0x%08" PFMT64x "\n", insn.packet_size);
      }
      if (insn.z) {
        number("delay", "%d\n", insn.z);
      }
      number("stack", "%s\n", r_anal_stackop_tostring(insn.stackop));
      {
        const char *mode = (insn.blue & R_ANAL_OP_TYPE_COND)
                               ? r_anal_cond_tostring(insn.cond)
                               : NULL;
        if (mode) {
          number("cond", "%s\n", mode);
        }
      }
      number("family", "%s\n", r_anal_op_family_to_string(insn.family));
      number("stackop", "%s\n", r_anal_stackop_tostring(insn.stackop));
      if (insn.prefix) {
        number("stackptr", "%" PFMT64u "\n", insn.prefix);
      }
    }
    free(mnem);
    r_anal_hint_free(hint);
    r_anal_op_fini(&insn);
  }
  r_anal_op_fini(&insn);
  if (fmt != '   j ')
    if (fmt == '   s ') {
      r_cons_printf("%d\n", dir);
    } else {
      r_cons_printf("]");
      r_cons_newline();
    }
  r_anal_esil_free(esil);
}