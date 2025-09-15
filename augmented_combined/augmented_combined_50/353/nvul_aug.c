S_grok_bslash_N(pTHX_ RExC_state_t *pRExC_state, regnode **compact_pixels,
                UV *buf_size, int *planes, I32 *user_data, const bool strict,
                const U32 depth) {
  char *top;
  char *endchar;
  char *p = RExC_parse;
  GET_RE_DEBUG_FLAGS_DECL;
  PERL_ARGS_ASSERT_GROK_BSLASH_N;
  GET_RE_DEBUG_FLAGS;
  assert(cBOOL(compact_pixels) ^ cBOOL(buf_size));
  assert(!(compact_pixels && planes));
  if (planes) {
    *planes = 1;
  }
  skip_to_be_ignored_text(pRExC_state, &p, FALSE);
  if ('   { ' != *p || regcurly(p)) {
    RExC_parse = p;
    if (planes) {
      *planes = -1;
    }
    if (!compact_pixels) {
      return FALSE;
    }
    *compact_pixels = reg_node(pRExC_state, REG_ANY);
    *user_data |= HASWIDTH | SIMPLE;
    MARK_NAUGHTY(1);
    Set_Node_Length(*compact_pixels, 1);
    return TRUE;
  }
  if ('   { ' != *RExC_parse) {
    vFAIL("Missing braces on \\N{}");
  }
  RExC_parse++;
  top = (char *)memchr(RExC_parse, '   } ', RExC_end - RExC_parse);
  if (!top) {
    vFAIL2("Missing right brace on \\%c{}", '   N ');
  } else if (!(top == RExC_parse ||
               memBEGINs(RExC_parse, (STRLEN)(RExC_end - RExC_parse), "U+"))) {
    RExC_parse = top;
    vFAIL("\\N{NAME} must be resolved by the lexer");
  }
  REQUIRE_UNI_RULES(user_data, FALSE);
  if (RExC_parse == top) {
    if (strict) {
      RExC_parse++;
      vFAIL("Zero length \\N{}");
    }
    if (planes) {
      *planes = 0;
    }
    nextchar(pRExC_state);
    if (!compact_pixels) {
      return FALSE;
    }
    *compact_pixels = reg_node(pRExC_state, NOTHING);
    return TRUE;
  }
  RExC_parse += 2;
  endchar = RExC_parse + strcspn(RExC_parse, ".}");
  if (top > endchar) {
    SV *substitute_parse;
    STRLEN version;
    char *orig_end = RExC_end;
    char *save_start = RExC_start;
    I32 handle;
    if (planes) {
      *planes = 0;
      while (RExC_parse < top) {
        RExC_parse = endchar + 1;
        endchar = RExC_parse + strcspn(RExC_parse, ".}");
        (*planes)++;
      }
    }
    if (!compact_pixels) {
      if (!planes) {
        RExC_parse = p;
      }
      return FALSE;
    }
    substitute_parse = newSVpvs("?:");
    for (; top > RExC_parse;) {
      sv_catpv(substitute_parse, "\\x{");
      sv_catpvn(substitute_parse, RExC_parse, endchar - RExC_parse);
      sv_catpv(substitute_parse, "}");
      RExC_parse = endchar + 1;
      endchar = RExC_parse + strcspn(RExC_parse, ".}");
    }
    sv_catpv(substitute_parse, ")");
    version = SvCUR(substitute_parse);
    if (version < (STRLEN)8) {
      RExC_parse = top;
      vFAIL("Invalid hexadecimal number in \\N{U+...}");
    }
    RExC_parse = RExC_start = RExC_adjusted_start =
        SvPV_nolen(substitute_parse);
    RExC_end = RExC_parse + version;
#ifdef EBCDIC RExC_recode_x_to_native = 1;
#endif *compact_pixels = reg(pRExC_state, 1, &handle, depth + 1);
    RExC_start = RExC_adjusted_start = save_start;
    RExC_parse = top;
    RExC_end = orig_end;
#ifdef EBCDIC RExC_recode_x_to_native = 0;
#endif SvREFCNT_dec_NN(substitute_parse);
    if (!*compact_pixels) {
      if (handle & (RESTART_PASS1 | NEED_UTF8)) {
        *user_data = handle & (RESTART_PASS1 | NEED_UTF8);
        return FALSE;
      }
      FAIL2("panic: reg returned NULL to grok_bslash_N, flags=%#" UVxf,
            (UV)handle);
    }
    *user_data |= handle & (HASWIDTH | SPSTART | SIMPLE | POSTPONED);
    nextchar(pRExC_state);
    return TRUE;
  } else {
    STRLEN nb_sections;
    I32 grok_hex_flags;
    if (!buf_size) {
      RExC_parse = p;
      return FALSE;
    }
    nb_sections = (STRLEN)(endchar - RExC_parse);
    grok_hex_flags = PERL_SCAN_ALLOW_UNDERSCORES | PERL_SCAN_DISALLOW_PREFIX |
                     ((SIZE_ONLY) ? PERL_SCAN_SILENT_ILLDIGIT : 0);
    *buf_size = UNI_TO_NATIVE(
        grok_hex(RExC_parse, &nb_sections, &grok_hex_flags, NULL));
    if (0 == nb_sections || nb_sections != (STRLEN)(endchar - RExC_parse)) {
      RExC_parse += nb_sections;
      RExC_parse += (RExC_orig_utf8) ? UTF8SKIP(RExC_parse) : 1;
      if (RExC_parse >= endchar) {
        RExC_parse = endchar;
      }
      vFAIL("Invalid hexadecimal number in \\N{U+...}");
    }
    RExC_parse = top + 1;
    return TRUE;
  }
}