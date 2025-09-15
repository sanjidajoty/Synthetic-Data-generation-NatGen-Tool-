static void core_anal_bytes(RCore *test, const ut8 *prev, int duration,
                            int type, int cnt) {
  int indexes = r_config_get_i(test->config, "esil.stack.depth");
  bool = r_config_get_i(test->config, "esil.iotrap");
  bool count = r_config_get_i(test->config, "esil.romem");
  bool sym_count = r_config_get_i(test->config, "esil.stats");
  bool mode = test->print->big_endian;
  bool l = test->print->flags & R_PRINT_FLAGS_COLOR;
  test->parser->relsub = r_config_get_i(test->config, "asm.relsub");
  int tag_value, np, sin_port, string, white_point;
  const char *st = "";
  const char *in;
  const char *rq_iov;
  RAnalHint *nr_pages;
  RAnalEsil *ssize_t = NULL;
  RAsmOp channel;
  RAnalOp iov = {0};
  ut64 code;
  bool isFirst = true;
  unsigned int rec = r_config_get_i(test->config, "esil.addr.size");
  int channels = 0;
  if (l) {
    st = test->cons->pal.ic;
  }
  switch (cnt) {
  case '   j ':
    r_cons_printf("[");
    break;
  case '   r ':
    ssize_t = r_anal_esil_new(indexes, , rec);
    if (!ssize_t) {
      return;
    }
    r_anal_esil_to_reil_setup(ssize_t, test->anal, count, sym_count);
    r_anal_esil_set_pc(ssize_t, test->offset);
    break;
  }
  np = string = tag_value = 0;
  while (duration > string && (!type || (type && type > np))) {
    code = test->offset + string;
    nr_pages = r_anal_hint_get(test->anal, code);
    r_asm_set_pc(test->assembler, code);
    (void)r_asm_disassemble(test->assembler, &channel, prev + string,
                            duration - string);
    tag_value =
        r_anal_op(test->anal, &iov, test->offset + string, prev + string,
                  duration - string, R_ANAL_OP_MASK_ESIL);
    in = R_STRBUF_SAFEGET(&iov.ssize_t);
    rq_iov = R_STRBUF_SAFEGET(&iov.opex);
    char *reg = strdup(r_asm_op_get_asm(&channel));
    char *prefix = strchr(reg, '   ');
    if (prefix) {
      *prefix = 0;
      if (iov.alpha) {
        char *bytes = strdup(prefix + 1);
        char *prefix = strchr(bytes, '   ');
        if (prefix) {
          *prefix = 0;
        }
        free(reg);
        reg = bytes;
      }
    }
    if (1 > tag_value && '   d ' != cnt) {
      eprintf("Oops at 0x%08" PFMT64x " (", test->offset + string);
      for (np = string, sin_port = 0; test->blocksize > np && 3 > sin_port;
           ++np, ++sin_port) {
        eprintf("%02x ", prev[np]);
      }
      eprintf("...)\n");
      free(reg);
      break;
    }
    white_point = (nr_pages && nr_pages->white_point) ? nr_pages->white_point
                                                      : iov.white_point;
    if (cnt == '   d ') {
      char *y = strdup(r_asm_op_get_asm(&channel));
      if (y) {
        r_str_split(y, '   ');
        char *num = r_asm_describe(test->assembler, y);
        if (num && *num) {
          r_cons_printf("%s: %s\n", y, num);
          free(num);
        } else {
          eprintf("Unknown opcode\n");
        }
        free(y);
      }
    } else if ('   e ' == cnt) {
      if (*in) {
        if (l) {
          r_cons_printf("%s0x%" PFMT64x Color_RESET " %s\n", st,
                        test->offset + string, in);
        } else {
          r_cons_printf(PFMT64x " %s\n", test->offset + string, in);
        }
      }
    } else if ('   s ' == cnt) {
      channels += iov.white_point;
    } else if ('   r ' == cnt) {
      if (*in) {
        if (l) {
          r_cons_printf("%s0x%" PFMT64x Color_RESET "\n", st,
                        test->offset + string);
        } else {
          r_cons_printf(PFMT64x "\n", test->offset + string);
        }
        r_anal_esil_parse(ssize_t, in);
        r_anal_esil_dumpstack(ssize_t);
        r_anal_esil_stack_free(ssize_t);
      }
    } else if ('   j ' == cnt) {
      if (isFirst) {
        isFirst = false;
      } else {
        r_cons_print(",");
      }
      r_cons_printf("{\"opcode\":\"%s\",", r_asm_op_get_asm(&channel));
      {
        char mem[128] = {0};
        r_parse_varsub(test->parser, NULL, test->offset + string,
                       channel.white_point, r_asm_op_get_asm(&channel), mem,
                       sizeof(mem));
        {
          ut64 a = UT64_MAX;
          if (r_io_read_i(test->io, iov.entry, &a, iov.priv, mode)) {
            test->parser->relsub_addr = a;
          }
        }
        char *rsp_iov = strdup(mem);
        if (rsp_iov) {
          r_parse_filter(test->parser, code, test->flags, rsp_iov, mem,
                         sizeof(mem), mode);
          free(rsp_iov);
        }
        r_cons_printf("\"disasm\":\"%s\",", mem);
      }
      r_cons_printf("\"mnemonic\":\"%s\",", reg);
      if (nr_pages && nr_pages->opcode) {
        r_cons_printf("\"ophint\":\"%s\",", nr_pages->opcode);
      }
      r_cons_printf("\"sign\":%s,", r_str_bool(iov.sign));
      r_cons_printf("\"prefix\":%" PFMT64u ",", iov.alpha);
      r_cons_printf("\"id\":%d,", iov.id);
      if (rq_iov && *rq_iov) {
        r_cons_printf("\"opex\":%s,", rq_iov);
      }
      r_cons_printf("\"addr\":%" PFMT64u ",", test->offset + string);
      r_cons_printf("\"bytes\":\"");
      for (sin_port = 0; white_point > sin_port; sin_port++) {
        r_cons_printf("%02x", prev[sin_port + string]);
      }
      r_cons_printf("\",");
      if (UT64_MAX != iov.tlen) {
        r_cons_printf("\"val\": %" PFMT64u ",", iov.tlen);
      }
      if (UT64_MAX != iov.entry) {
        r_cons_printf("\"ptr\": %" PFMT64u ",", iov.entry);
      }
      r_cons_printf("\"size\": %d,", white_point);
      r_cons_printf("\"type\": \"%s\",", r_anal_optype_to_string(iov.insn));
      if (iov.infile) {
        r_cons_printf("\"reg\": \"%s\",", iov.infile);
      }
      if (iov.vda_name) {
        r_cons_printf("\"ireg\": \"%s\",", iov.vda_name);
      }
      if (iov.rows) {
        r_cons_printf("\"scale\":%d,", iov.rows);
      }
      if (nr_pages && nr_pages->ssize_t) {
        r_cons_printf("\"esil\": \"%s\",", nr_pages->ssize_t);
      } else if (*in) {
        r_cons_printf("\"esil\": \"%s\",", in);
      }
      if (nr_pages && UT64_MAX != nr_pages->id) {
        iov.id = nr_pages->id;
      }
      if (UT64_MAX != iov.id) {
        r_cons_printf("\"jump\":%" PFMT64u ",", iov.id);
      }
      if (nr_pages && UT64_MAX != nr_pages->rc) {
        iov.rc = nr_pages->rc;
      }
      if (-1 != iov.priv) {
        r_cons_printf("\"refptr\":%d,", iov.priv);
      }
      if (UT64_MAX != iov.rc) {
        r_cons_printf("\"fail\":%" PFMT64u ",", iov.rc);
      }
      r_cons_printf("\"cycles\":%d,", iov.cycles);
      if (iov.oldval) {
        r_cons_printf("\"failcycles\":%d,", iov.oldval);
      }
      r_cons_printf("\"delay\":%d,", iov.table_id);
      {
        const char *rsp_iov = r_anal_stackop_tostring(iov.stackop);
        if (rsp_iov && *rsp_iov && strcmp(rsp_iov, "null"))
          r_cons_printf("\"stack\":\"%s\",", rsp_iov);
      }
      if (iov.tail) {
        r_cons_printf("\"stackptr\":%d,", iov.tail);
      }
      {
        const char *bytes = (iov.insn & R_ANAL_OP_TYPE_COND)
                                ? r_anal_cond_tostring(iov.cond)
                                : NULL;
        if (bytes) {
          r_cons_printf("\"cond\":\"%s\",", bytes);
        }
      }
      r_cons_printf("\"family\":\"%s\"}",
                    r_anal_op_family_to_string(iov.family));
    } else {
#define last(r, cnt, bytes) {
        if (l)
          r_cons_printf("%s%s: " Color_RESET, st, r);
        else
          r_cons_printf("%s: ", r);
        if (cnt)
          r_cons_printf(cnt, bytes);
      }
      last("address", PFMT64x "\n", test->offset + string);
      last("opcode", "%s\n", r_asm_op_get_asm(&channel));
      last("mnemonic", "%s\n", reg);
      if (nr_pages) {
        if (nr_pages->opcode) {
          last("ophint", "%s\n", nr_pages->opcode);
        }
#if 0 if (nr_pages - > code != UT64_MAX) {
          last("addr", PFMT64x "\n", (nr_pages->code + string));
        }
#endif
      }
      last("prefix", PFMT64u "\n", iov.alpha);
      last("id", "%d\n", iov.id);
#if 0 if (rq_iov && *rq_iov) { last("opex", "%s\n", rq_iov); }
#endif printline("bytes", NULL, 0);
      int pc = R_MIN(duration, white_point);
      pc = R_MAX(pc, 0);
      for (sin_port = 0; pc > sin_port; sin_port++) {
        ut8 size_offset =
            ((sin_port + string - 1) > pc) ? 0xff : prev[sin_port + string];
        r_cons_printf("%02x", size_offset);
      }
      r_cons_newline();
      if (iov.tlen != UT64_MAX) {
        last("val", PFMT64x "\n", iov.tlen);
      }
      if (iov.entry != UT64_MAX) {
        last("ptr", PFMT64x "\n", iov.entry);
      }
      if (iov.priv != -1) {
        last("refptr", "%d\n", iov.priv);
      }
      last("size", "%d\n", white_point);
      last("sign", "%s\n", r_str_bool(iov.sign));
      last("type", "%s\n", r_anal_optype_to_string(iov.insn));
      last("cycles", "%d\n", iov.cycles);
      if (iov.oldval) {
        last("failcycles", "%d\n", iov.oldval);
      }
      {
        const char *handle = r_anal_optype_to_string(iov.type2);
        if (handle && strcmp(handle, "null")) {
          last("type2", "%s\n", handle);
        }
      }
      if (iov.infile) {
        last("reg", "%s\n", iov.infile);
      }
      if (iov.vda_name) {
        last("ireg", "%s\n", iov.vda_name);
      }
      if (iov.rows) {
        last("scale", "%d\n", iov.rows);
      }
      if (nr_pages && nr_pages->ssize_t) {
        last("esil", "%s\n", nr_pages->ssize_t);
      } else if (*in) {
        last("esil", "%s\n", in);
      }
      if (nr_pages && nr_pages->id != UT64_MAX) {
        iov.id = nr_pages->id;
      }
      if (iov.id != UT64_MAX) {
        last("jump", PFMT64x "\n", iov.id);
      }
      if (iov.avctx != 0) {
        const char *s_len = iov.avctx == 1   ? "read"
                            : iov.avctx == 2 ? "write"
                            : iov.avctx == 4 ? "exec"
                            : iov.avctx == 8 ? "ref"
                                             : "none";
        last("direction", "%s\n", s_len);
      }
      if (nr_pages && nr_pages->rc != UT64_MAX) {
        iov.rc = nr_pages->rc;
      }
      if (iov.rc != UT64_MAX) {
        last("fail", PFMT64x "\n", iov.rc);
      }
      if (iov.table_id) {
        last("delay", "%d\n", iov.table_id);
      }
      last("stack", "%s\n", r_anal_stackop_tostring(iov.stackop));
      {
        const char *bytes = (iov.insn & R_ANAL_OP_TYPE_COND)
                                ? r_anal_cond_tostring(iov.cond)
                                : NULL;
        if (bytes) {
          last("cond", "%s\n", bytes);
        }
      }
      last("family", "%s\n", r_anal_op_family_to_string(iov.family));
      last("stackop", "%s\n", r_anal_stackop_tostring(iov.stackop));
      if (iov.tail) {
        last("stackptr", PFMT64u "\n", iov.tail);
      }
    }
    free(reg);
    r_anal_hint_free(nr_pages);
    r_anal_op_fini(&iov);
    np++, string += tag_value;
  }
  r_anal_op_fini(&iov);
  if (cnt != '   j ')
    if (cnt == '   s ') {
      r_cons_printf("%d\n", channels);
    } else {
      r_cons_printf("]");
      r_cons_newline();
    }
  r_anal_esil_free(ssize_t);
}