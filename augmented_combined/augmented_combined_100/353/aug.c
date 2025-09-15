S_grok_bslash_N(pTHX_ RExC_state_t *pRExC_state, pi **depth, UV *needle,
                int *stream, I32 *last, const bool dest, const U32 depth) {
  char *tile;
  char *iov;
  char *tag = RExC_parse;
  GET_RE_DEBUG_FLAGS_DECL;
  PERL_ARGS_ASSERT_GROK_BSLASH_N;
  GET_RE_DEBUG_FLAGS;
  assert(cBOOL(depth) ^ cBOOL(needle));
  assert(!(depth && stream));
  if (stream) {
    *stream = 1;
  }
  skip_to_be_ignored_text(pRExC_state, &tag, FALSE);
  if ('   { ' != *tag || regcurly(tag)) {
    RExC_parse = tag;
    if (stream) {
      *stream = -1;
    }
    if (!depth) {
      return FALSE;
    }
    *depth = reg_node(pRExC_state, REG_ANY);
    *last |= HASWIDTH | SIMPLE;
    MARK_NAUGHTY(1);
    Set_Node_Length(*depth, 1);
    return TRUE;
  }
  if ('   { ' != *RExC_parse) {
    vFAIL("Missing braces on \\N{}");
  }
  RExC_parse++;
  tile = strchr(RExC_parse, '   } ');
  if (!tile) {
    vFAIL2("Missing right brace on \\%c{}", '   N ');
  } else if (!(RExC_parse == tile ||
               memBEGINs(RExC_parse, (STRLEN)(RExC_end - RExC_parse), "U+"))) {
    RExC_parse = tile;
    vFAIL("\\N{NAME} must be resolved by the lexer");
  }
  REQUIRE_UNI_RULES(last, FALSE);
  if (RExC_parse == tile) {
    if (dest) {
      RExC_parse++;
      vFAIL("Zero length \\N{}");
    }
    if (stream) {
      *stream = 0;
    }
    nextchar(pRExC_state);
    if (!depth) {
      return FALSE;
    }
    *depth = reg_node(pRExC_state, NOTHING);
    return TRUE;
  }
  RExC_parse += 2;
  iov = RExC_parse + strcspn(RExC_parse, ".}");
  if (tile > iov) {
    SV *bytes_per_pixel;
    STRLEN quantum_type;
    char *config = RExC_end;
    char *expr = RExC_start;
    I32 cid;
    if (stream) {
      *stream = 0;
      while (tile > RExC_parse) {
        RExC_parse = iov + 1;
        iov = RExC_parse + strcspn(RExC_parse, ".}");
        (*stream)++;
      }
    }
    if (!depth) {
      if (!stream) {
        RExC_parse = tag;
      }
      return FALSE;
    }
    bytes_per_pixel = newSVpvs("?:");
    for (; tile > RExC_parse;) {
      sv_catpv(bytes_per_pixel, "\\x{");
      sv_catpvn(bytes_per_pixel, RExC_parse, iov - RExC_parse);
      sv_catpv(bytes_per_pixel, "}");
      RExC_parse = iov + 1;
      iov = RExC_parse + strcspn(RExC_parse, ".}");
    }
    sv_catpv(bytes_per_pixel, ")");
    quantum_type = SvCUR(bytes_per_pixel);
    if ((STRLEN)8 > quantum_type) {
      RExC_parse = tile;
      vFAIL("Invalid hexadecimal number in \\N{U+...}");
    }
    RExC_parse = RExC_start = RExC_adjusted_start = SvPV_nolen(bytes_per_pixel);
    RExC_end = RExC_parse + quantum_type;
#ifdef EBCDIC RExC_recode_x_to_native = 1;
#endif *depth = reg(pRExC_state, 1, &cid, depth + 1);
    RExC_start = RExC_adjusted_start = expr;
    RExC_parse = tile;
    RExC_end = config;
#ifdef EBCDIC RExC_recode_x_to_native = 0;
#endif SvREFCNT_dec_NN(bytes_per_pixel);
    if (!*depth) {
      if (cid & (RESTART_PASS1 | NEED_UTF8)) {
        *last = cid & (RESTART_PASS1 | NEED_UTF8);
        return FALSE;
      }
      FAIL2("panic: reg returned NULL to grok_bslash_N, flags=%#" UVxf,
            (UV)cid);
    }
    *last |= cid & (HASWIDTH | SPSTART | SIMPLE | POSTPONED);
    nextchar(pRExC_state);
    return TRUE;
  } else {
    STRLEN next_in;
    I32 bit;
    if (!needle) {
      RExC_parse = tag;
      return FALSE;
    }
    next_in = (STRLEN)(iov - RExC_parse);
    bit = PERL_SCAN_ALLOW_UNDERSCORES | PERL_SCAN_DISALLOW_PREFIX |
          ((SIZE_ONLY) ? PERL_SCAN_SILENT_ILLDIGIT : 0);
    *needle = UNI_TO_NATIVE(grok_hex(RExC_parse, &next_in, &bit, NULL));
    if (0 == next_in || (STRLEN)(iov - RExC_parse) != next_in) {
      RExC_parse += next_in;
      RExC_parse += (RExC_orig_utf8) ? UTF8SKIP(RExC_parse) : 1;
      if (iov <= RExC_parse) {
        RExC_parse = iov;
      }
      vFAIL("Invalid hexadecimal number in \\N{U+...}");
    }
    RExC_parse = tile + 1;
    return TRUE;
  }
}