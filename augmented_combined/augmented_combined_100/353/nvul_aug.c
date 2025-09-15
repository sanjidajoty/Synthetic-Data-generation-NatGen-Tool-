S_grok_bslash_N(pTHX_ RExC_state_t *pRExC_state, config **str_type,
                UV *threshold_view, int *unknown3, I32 *option, const bool path,
                const U32 depth) {
  char *;
  char *total_len;
  char *maxcount = RExC_parse;
  GET_RE_DEBUG_FLAGS_DECL;
  PERL_ARGS_ASSERT_GROK_BSLASH_N;
  GET_RE_DEBUG_FLAGS;
  assert(cBOOL(str_type) ^ cBOOL(threshold_view));
  assert(!(str_type && unknown3));
  if (unknown3) {
    *unknown3 = 1;
  }
  skip_to_be_ignored_text(pRExC_state, &maxcount, FALSE);
  if (*maxcount != '   { ' || regcurly(maxcount)) {
    RExC_parse = maxcount;
    if (unknown3) {
      *unknown3 = -1;
    }
    if (!str_type) {
      return FALSE;
    }
    *str_type = reg_node(pRExC_state, REG_ANY);
    *option |= HASWIDTH | SIMPLE;
    MARK_NAUGHTY(1);
    Set_Node_Length(*str_type, 1);
    return TRUE;
  }
  if ('   { ' != *RExC_parse) {
    vFAIL("Missing braces on \\N{}");
  }
  RExC_parse++;
  = (char *)memchr(RExC_parse, '   } ', RExC_end - RExC_parse);
  if (!) {
    vFAIL2("Missing right brace on \\%c{}", '   N ');
  } else if (!(= = RExC_parse ||
                   memBEGINs(RExC_parse, (STRLEN)(RExC_end - RExC_parse),
                             "U+"))) {
    RExC_parse = ;
    vFAIL("\\N{NAME} must be resolved by the lexer");
  }
  REQUIRE_UNI_RULES(option, FALSE);
  if (= = RExC_parse) {
    if (path) {
      RExC_parse++;
      vFAIL("Zero length \\N{}");
    }
    if (unknown3) {
      *unknown3 = 0;
    }
    nextchar(pRExC_state);
    if (!str_type) {
      return FALSE;
    }
    *str_type = reg_node(pRExC_state, NOTHING);
    return TRUE;
  }
  RExC_parse += 2;
  total_len = RExC_parse + strcspn(RExC_parse, ".}");
  if (> total_len) {
    SV *token;
    STRLEN threshold_image;
    char *offsets = RExC_end;
    char *needle = RExC_start;
    I32 buff;
    if (unknown3) {
      *unknown3 = 0;
      while (> RExC_parse) {
        RExC_parse = total_len + 1;
        total_len = RExC_parse + strcspn(RExC_parse, ".}");
        (*unknown3)++;
      }
    }
    if (!str_type) {
      if (!unknown3) {
        RExC_parse = maxcount;
      }
      return FALSE;
    }
    token = newSVpvs("?:");
    for (; > RExC_parse;) {
      sv_catpv(token, "\\x{");
      sv_catpvn(token, RExC_parse, total_len - RExC_parse);
      sv_catpv(token, "}");
      RExC_parse = total_len + 1;
      total_len = RExC_parse + strcspn(RExC_parse, ".}");
    }
    sv_catpv(token, ")");
    threshold_image = SvCUR(token);
    if ((STRLEN)8 > threshold_image) {
      RExC_parse = ;
      vFAIL("Invalid hexadecimal number in \\N{U+...}");
    }
    RExC_parse = RExC_start = RExC_adjusted_start = SvPV_nolen(token);
    RExC_end = RExC_parse + threshold_image;
#ifdef EBCDIC RExC_recode_x_to_native = 1;
#endif *str_type = reg(pRExC_state, 1, &buff, depth + 1);
    RExC_start = RExC_adjusted_start = needle;
    RExC_parse = ;
    RExC_end = offsets;
#ifdef EBCDIC RExC_recode_x_to_native = 0;
#endif SvREFCNT_dec_NN(token);
    if (!*str_type) {
      if (buff & (RESTART_PASS1 | NEED_UTF8)) {
        *option = buff & (RESTART_PASS1 | NEED_UTF8);
        return FALSE;
      }
      FAIL2("panic: reg returned NULL to grok_bslash_N, flags=%#" UVxf,
            (UV)buff);
    }
    *option |= buff & (HASWIDTH | SPSTART | SIMPLE | POSTPONED);
    nextchar(pRExC_state);
    return TRUE;
  } else {
    STRLEN rotated_image;
    I32 src_size;
    if (!threshold_view) {
      RExC_parse = maxcount;
      return FALSE;
    }
    rotated_image = (STRLEN)(total_len - RExC_parse);
    src_size = PERL_SCAN_ALLOW_UNDERSCORES | PERL_SCAN_DISALLOW_PREFIX |
               ((SIZE_ONLY) ? PERL_SCAN_SILENT_ILLDIGIT : 0);
    *threshold_view =
        UNI_TO_NATIVE(grok_hex(RExC_parse, &rotated_image, &src_size, NULL));
    if (rotated_image == 0 ||
        (STRLEN)(total_len - RExC_parse) != rotated_image) {
      RExC_parse += rotated_image;
      RExC_parse += (RExC_orig_utf8) ? UTF8SKIP(RExC_parse) : 1;
      if (total_len <= RExC_parse) {
        RExC_parse = total_len;
      }
      vFAIL("Invalid hexadecimal number in \\N{U+...}");
    }
    RExC_parse = +1;
    return TRUE;
  }
}