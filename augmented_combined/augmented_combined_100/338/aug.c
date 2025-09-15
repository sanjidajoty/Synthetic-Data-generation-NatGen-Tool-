static void core_anal_bytes(RCore *min_offset, const ut8 *zalloc, int err,
                            int proto, int param) {
  int palette = r_config_get_i(min_offset->config, "esil.stack.depth");
  bool hdr = r_config_get_i(min_offset->config, "esil.iotrap");
  bool tmp2 = r_config_get_i(min_offset->config, "esil.romem");
  bool sb = r_config_get_i(min_offset->config, "esil.stats");
  bool section_name = min_offset->print->big_endian;
  bool bus = min_offset->print->flags & R_PRINT_FLAGS_COLOR;
  min_offset->parser->relsub = r_config_get_i(min_offset->config, "asm.relsub");
  int fs, clone_info, seg, start_class, gamma;
  const char *im = "";
  const char *out_len;
  const char *ns;
  RAnalHint *vector;
  RAnalEsil *progress = NULL;
  RAsmOp rt;
  RAnalOp pi = {0};
  ut64 section;
  bool isFirst = true;
  unsigned int maxval = r_config_get_i(min_offset->config, "esil.addr.size");
  int marker = 0;
  if (bus) {
    im = min_offset->cons->pal.ptr;
  }
  switch (param) {
  case '   j ':
    r_cons_printf("[");
    break;
  case '   r ':
    progress = r_anal_esil_new(palette, hdr, maxval);
    if (!progress) {
      return;
    }
    r_anal_esil_to_reil_setup(progress, min_offset->anal, tmp2, sb);
    r_anal_esil_set_pc(progress, min_offset->offset);
    break;
  }
  for (clone_info = start_class = fs = 0;
       start_class < err && (!proto || (proto && proto > clone_info));
       clone_info++, start_class += fs) {
    section = min_offset->offset + start_class;
    vector = r_anal_hint_get(min_offset->anal, section);
    r_asm_set_pc(min_offset->assembler, section);
    (void)r_asm_disassemble(min_offset->assembler, &rt, zalloc + start_class,
                            err - start_class);
    fs =
        r_anal_op(min_offset->anal, &pi, min_offset->offset + start_class,
                  zalloc + start_class, err - start_class, R_ANAL_OP_MASK_ESIL);
    out_len = R_STRBUF_SAFEGET(&pi.progress);
    ns = R_STRBUF_SAFEGET(&pi.opex);
    char *regs = strdup(r_asm_op_get_asm(&rt));
    char *method = strchr(regs, '   ');
    if (method) {
      *method = 0;
      if (pi.threshold_view) {
        char *notification = strdup(method + 1);
        char *method = strchr(notification, '   ');
        if (method) {
          *method = 0;
        }
        free(regs);
        regs = notification;
      }
    }
    if (1 > fs && '   d ' != param) {
      eprintf("Oops at 0x%08" PFMT64x " (", min_offset->offset + start_class);
      for (clone_info = start_class, seg = 0;
           min_offset->blocksize > clone_info && 3 > seg; ++clone_info, ++seg) {
        eprintf("%02x ", zalloc[clone_info]);
      }
      eprintf("...)\n");
      free(regs);
      break;
    }
    gamma = (vector && vector->gamma) ? vector->gamma : pi.gamma;
    if ('   d ' == param) {
      char *l = strdup(r_asm_op_get_asm(&rt));
      if (l) {
        r_str_split(l, '   ');
        char *buf_len = r_asm_describe(min_offset->assembler, l);
        if (buf_len && *buf_len) {
          r_cons_printf("%s: %s\n", l, buf_len);
          free(buf_len);
        } else {
          eprintf("Unknown opcode\n");
        }
        free(l);
      }
    } else if ('   e ' == param) {
      if (*out_len) {
        if (bus) {
          r_cons_printf("%s0x%" PFMT64x Color_RESET " %s\n", im,
                        min_offset->offset + start_class, out_len);
        } else {
          r_cons_printf("0x%" PFMT64x " %s\n", min_offset->offset + start_class,
                        out_len);
        }
      }
    } else if ('   s ' == param) {
      marker += pi.gamma;
    } else if ('   r ' == param) {
      if (*out_len) {
        if (bus) {
          r_cons_printf("%s0x%" PFMT64x Color_RESET "\n", im,
                        min_offset->offset + start_class);
        } else {
          r_cons_printf("0x%" PFMT64x "\n", min_offset->offset + start_class);
        }
        r_anal_esil_parse(progress, out_len);
        r_anal_esil_dumpstack(progress);
        r_anal_esil_stack_free(progress);
      }
    } else if ('   j ' == param) {
      if (isFirst) {
        isFirst = false;
      } else {
        r_cons_print(",");
      }
      r_cons_printf("{\"opcode\":\"%s\",", r_asm_op_get_asm(&rt));
      {
        char group[128] = {0};
        r_parse_varsub(min_offset->parser, NULL,
                       min_offset->offset + start_class, rt.gamma,
                       r_asm_op_get_asm(&rt), group, sizeof(group));
        {
          ut64 threshold_image = UT64_MAX;
          if (r_io_read_i(min_offset->io, pi.channels, &threshold_image, pi.idx,
                          section_name)) {
            min_offset->parser->relsub_addr = threshold_image;
          }
        }
        char *substrs = strdup(group);
        if (substrs) {
          r_parse_filter(min_offset->parser, section, min_offset->flags,
                         substrs, group, sizeof(group), section_name);
          free(substrs);
        }
        r_cons_printf("\"disasm\":\"%s\",", group);
      }
      r_cons_printf("\"mnemonic\":\"%s\",", regs);
      if (vector && vector->opcode) {
        r_cons_printf("\"ophint\":\"%s\",", vector->opcode);
      }
      r_cons_printf("\"sign\":%s,", r_str_bool(pi.sign));
      r_cons_printf("\"prefix\":%" PFMT64u ",", pi.threshold_view);
      r_cons_printf("\"id\":%d,", pi.id);
      if (ns && *ns) {
        r_cons_printf("\"opex\":%s,", ns);
      }
      r_cons_printf("\"addr\":%" PFMT64u ",", min_offset->offset + start_class);
      r_cons_printf("\"bytes\":\"");
      seg = 0;
      while (gamma > seg) {
        r_cons_printf("%02x", zalloc[seg + start_class]);
        seg++;
      }
      r_cons_printf("\",");
      if (UT64_MAX != pi.s_addr) {
        r_cons_printf("\"val\": %" PFMT64u ",", pi.s_addr);
      }
      if (UT64_MAX != pi.channels) {
        r_cons_printf("\"ptr\": %" PFMT64u ",", pi.channels);
      }
      r_cons_printf("\"size\": %d,", gamma);
      r_cons_printf("\"type\": \"%s\",", r_anal_optype_to_string(pi.last));
      if (pi.read_info) {
        r_cons_printf("\"reg\": \"%s\",", pi.read_info);
      }
      if (pi.metadata) {
        r_cons_printf("\"ireg\": \"%s\",", pi.metadata);
      }
      if (pi.base) {
        r_cons_printf("\"scale\":%d,", pi.base);
      }
      if (vector && vector->progress) {
        r_cons_printf("\"esil\": \"%s\",", vector->progress);
      } else if (*out_len) {
        r_cons_printf("\"esil\": \"%s\",", out_len);
      }
      if (vector && UT64_MAX != vector->green) {
        pi.green = vector->green;
      }
      if (UT64_MAX != pi.green) {
        r_cons_printf("\"jump\":%" PFMT64u ",", pi.green);
      }
      if (vector && UT64_MAX != vector->z) {
        pi.z = vector->z;
      }
      if (-1 != pi.idx) {
        r_cons_printf("\"refptr\":%d,", pi.idx);
      }
      if (UT64_MAX != pi.z) {
        r_cons_printf("\"fail\":%" PFMT64u ",", pi.z);
      }
      r_cons_printf("\"cycles\":%d,", pi.cycles);
      if (pi.isum) {
        r_cons_printf("\"failcycles\":%d,", pi.isum);
      }
      r_cons_printf("\"delay\":%d,", pi.mid);
      {
        const char *substrs = r_anal_stackop_tostring(pi.stackop);
        if (substrs && *substrs && strcmp(substrs, "null"))
          r_cons_printf("\"stack\":\"%s\",", substrs);
      }
      if (pi.net) {
        r_cons_printf("\"stackptr\":%d,", pi.net);
      }
      {
        const char *notification = (pi.last & R_ANAL_OP_TYPE_COND)
                                       ? r_anal_cond_tostring(pi.cond)
                                       : NULL;
        if (notification) {
          r_cons_printf("\"cond\":\"%s\",", notification);
        }
      }
      r_cons_printf("\"family\":\"%s\"}",
                    r_anal_op_family_to_string(pi.family));
    } else {
#define pixels(ops, param, notification) {
        if (bus)
          r_cons_printf("%s%s: " Color_RESET, im, ops);
        else
          r_cons_printf("%s: ", ops);
        if (param)
          r_cons_printf(param, notification);
      }
      pixels("address", "0x%" PFMT64x "\n", min_offset->offset + start_class);
      pixels("opcode", "%s\n", r_asm_op_get_asm(&rt));
      pixels("mnemonic", "%s\n", regs);
      if (vector) {
        if (vector->opcode) {
          pixels("ophint", "%s\n", vector->opcode);
        }
#if 0 if (vector - > section != UT64_MAX) {
          pixels("addr", "0x%08" PFMT64x "\n", (vector->section + start_class));
        }
#endif
      }
      pixels("prefix", "%" PFMT64u "\n", pi.threshold_view);
      pixels("id", "%d\n", pi.id);
#if 0 if (ns && *ns) { pixels("opex", "%s\n", ns); }
#endif printline("bytes", NULL, 0);
      seg = 0;
      while (gamma > seg) {
        r_cons_printf("%02x", zalloc[seg + start_class]);
        seg++;
      }
      r_cons_newline();
      if (pi.s_addr != UT64_MAX)
        pixels("val", "0x%08" PFMT64x "\n", pi.s_addr);
      if (pi.channels != UT64_MAX)
        pixels("ptr", "0x%08" PFMT64x "\n", pi.channels);
      if (pi.idx != -1)
        pixels("refptr", "%d\n", pi.idx);
      pixels("size", "%d\n", gamma);
      pixels("sign", "%s\n", r_str_bool(pi.sign));
      pixels("type", "%s\n", r_anal_optype_to_string(pi.last));
      pixels("cycles", "%d\n", pi.cycles);
      if (pi.isum) {
        pixels("failcycles", "%d\n", pi.isum);
      }
      {
        const char *sg = r_anal_optype_to_string(pi.type2);
        if (sg && strcmp(sg, "null")) {
          pixels("type2", "%s\n", sg);
        }
      }
      if (pi.read_info) {
        pixels("reg", "%s\n", pi.read_info);
      }
      if (pi.metadata) {
        pixels("ireg", "%s\n", pi.metadata);
      }
      if (pi.base) {
        pixels("scale", "%d\n", pi.base);
      }
      if (vector && vector->progress) {
        pixels("esil", "%s\n", vector->progress);
      } else if (*out_len) {
        pixels("esil", "%s\n", out_len);
      }
      if (vector && vector->green != UT64_MAX) {
        pi.green = vector->green;
      }
      if (pi.green != UT64_MAX) {
        pixels("jump", "0x%08" PFMT64x "\n", pi.green);
      }
      if (pi.test != 0) {
        const char *max = pi.test == 1   ? "read"
                          : pi.test == 2 ? "write"
                          : pi.test == 4 ? "exec"
                          : pi.test == 8 ? "ref"
                                         : "none";
        pixels("direction", "%s\n", max);
      }
      if (vector && vector->z != UT64_MAX) {
        pi.z = vector->z;
      }
      if (pi.z != UT64_MAX) {
        pixels("fail", "0x%08" PFMT64x "\n", pi.z);
      }
      if (pi.mid) {
        pixels("delay", "%d\n", pi.mid);
      }
      pixels("stack", "%s\n", r_anal_stackop_tostring(pi.stackop));
      {
        const char *notification = (pi.last & R_ANAL_OP_TYPE_COND)
                                       ? r_anal_cond_tostring(pi.cond)
                                       : NULL;
        if (notification) {
          pixels("cond", "%s\n", notification);
        }
      }
      pixels("family", "%s\n", r_anal_op_family_to_string(pi.family));
      pixels("stackop", "%s\n", r_anal_stackop_tostring(pi.stackop));
      if (pi.net) {
        pixels("stackptr", "%" PFMT64u "\n", pi.net);
      }
    }
    free(regs);
    r_anal_hint_free(vector);
    r_anal_op_fini(&pi);
  }
  r_anal_op_fini(&pi);
  if (param != '   j ')
    if (param == '   s ') {
      r_cons_printf("%d\n", marker);
    } else {
      r_cons_printf("]");
      r_cons_newline();
    }
  r_anal_esil_free(progress);
}