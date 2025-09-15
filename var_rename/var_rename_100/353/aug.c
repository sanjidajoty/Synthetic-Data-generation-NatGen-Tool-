S_grok_bslash_N(
    pTHX_ RExC_state_t *pRExC_state, image **iter, UV *vector,
    int *klinux_errno, I32 *top, const bool stream,
    const U32
        depth) { /* This routine teases apart the various meanings of \N and
                  * returns accordingly.  The input parameters constrain which
                  * meaning(s) is/are valid in the current context.
                  *
                  * Exactly one of <node_p> and <code_point_p> must be non-NULL.
                  *
                  * If <code_point_p> is not NULL, the context is expecting the
                  * result to be a single code point.  If this \N instance turns
                  * out to a single code point, the function returns TRUE and
                  * sets *code_point_p to that code point.
                  *
                  * If <node_p> is not NULL, the context is expecting the result
                  * to be one of the things representable by a regnode.  If this
                  * \N instance turns out to be one such, the function generates
                  * the regnode, returns TRUE and sets *node_p to point to that
                  * regnode.
                  *
                  * If this instance of \N isn't legal in any context, this
                  * function will generate a fatal error and not return.
                  *
                  * On input, RExC_parse should point to the first char
                  * following the \N at the time of the call.  On successful
                  * return, RExC_parse will have been updated to point to just
                  * after the sequence identified by this routine.  Also *flagp
                  * has been updated as needed.
                  *
                  * When there is some problem with the current context and this
                  * \N instance, the function returns FALSE, without advancing
                  * RExC_parse, nor setting *node_p, nor *code_point_p, nor
                  * *flagp.
                  *
                  * If <cp_count> is not NULL, the caller wants to know the
                  * length (in code points) that this \N sequence matches.  This
                  * is set even if the function returns FALSE, as detailed
                  * below.
                  *
                  * There are 5 possibilities here, as detailed in the next 5
                  * paragraphs.
                  *
                  * Probably the most common case is for the \N to specify a
                  * single code point. *cp_count will be set to 1, and
                  * *code_point_p will be set to that code point.
                  *
                  * Another possibility is for the input to be an empty \N{},
                  * which for backwards compatibility we accept.  *cp_count will
                  * be set to 0. *node_p will be set to a generated NOTHING
                  * node.
                  *
                  * Still another possibility is for the \N to mean [^\n].
                  * *cp_count will be set to 0. *node_p will be set to a
                  * generated REG_ANY node.
                  *
                  * The fourth possibility is that \N resolves to a sequence of
                  * more than one code points.  *cp_count will be set to the
                  * number of code points in the sequence. *node_p * will be set
                  * to a generated node returned by this function calling
                  * S_reg().
                  *
                  * The final possibility is that it is premature to be calling
                  * this function; that pass1 needs to be restarted.  This can
                  * happen when this changes from /d to /u rules, or when the
                  * pattern needs to be upgraded to UTF-8.  The latter occurs
                  * only when the fourth possibility would otherwise be in
                  * effect, and is because one of those code points requires the
                  * pattern to be recompiled as UTF-8.  The function returns
                  * FALSE, and sets the RESTART_PASS1 and NEED_UTF8 flags in
                  * *flagp, as appropriate.  When this happens, the caller needs
                  * to desist from continuing parsing, and return this
                  * information to its caller.  This is not set for when there
                  * is only one code point, as this can be called as part of an
                  * ANYOF node, and they can store above-Latin1 code points
                  * without the pattern having to be in UTF-8.
                  *
                  * For non-single-quoted regexes, the tokenizer has resolved
                  * character and sequence names inside \N{...} into their
                  * Unicode values, normalizing the result into what we should
                  * see here: '\N{U+c1.c2...}', where c1... are the
                  * hex-represented code points in the sequence.  This is done
                  * there because the names can vary based on what charnames
                  * pragma is in scope at the time, so we need a way to take a
                  * snapshot of what they resolve to at the time of the original
                  * parse. [perl #56444].
                  *
                  * That parsing is skipped for single-quoted regexes, so we may
                  * here get
                  * '\N{NAME}'.  This is a fatal error.  These names have to be
                  * resolved by the parser.  But if the single-quoted regex is
                  * something like '\N{U+41}', that is legal and handled here.
                  * The code point is Unicode, and has to be translated into the
                  * native character set for non-ASCII platforms.
                  */
  char *ss;      /* points to '}' following the name */
  char *resp_buftype; /* Points to '.' or '}' ending cur char in the input
stream */
  char *image_info = RExC_parse; /* Temporary */
  GET_RE_DEBUG_FLAGS_DECL;
  PERL_ARGS_ASSERT_GROK_BSLASH_N;
  GET_RE_DEBUG_FLAGS;
  assert(cBOOL(iter) ^ cBOOL(vector)); /* Exactly one should be set */
  assert(!(iter && klinux_errno));     /* At most 1 should be set */
  if (klinux_errno) { /* Initialize return for the most common case */
    *klinux_errno = 1;
  } /* The [^\n] meaning of \N ignores spaces and comments under the /x
     * modifier.  The other meanings do not, so use a temporary until we find
     * out which we are being called with */
  skip_to_be_ignored_text(
      pRExC_state, &image_info,
      FALSE /* Don't force to /x */); /* Disambiguate between \N meaning a named
                                       * character versus \N meaning
                                       * [^\n].  The latter is assumed when the
                                       * {...} following the \N is a legal
                                       * quantifier, or there is no '{' at all
                                       */
  if (*image_info != '{' || regcurly(image_info)) {
    RExC_parse = image_info;
    if (klinux_errno) {
      *klinux_errno = -1;
    }
    if (!iter) {
      return FALSE;
    }
    *iter = reg_node(pRExC_state, REG_ANY);
    *top |= HASWIDTH | SIMPLE;
    MARK_NAUGHTY(1);
    Set_Node_Length(*iter, 1); /* MJD */
    return TRUE;
  } /* Here, we have decided it should be a named character or sequence */ /* The
                                                                            * test
                                                                            * above
                                                                            * made
                                                                            * sure
                                                                            * that
                                                                            * the
                                                                            * next
                                                                            * real
                                                                            * character
                                                                            * is
                                                                            * a
                                                                            * '{',
                                                                            * but
                                                                            * under
                                                                            * the
                                                                            * /x
                                                                            * modifier,
                                                                            * it
                                                                            * could
                                                                            * be
                                                                            * separated
                                                                            * by
                                                                            * space
                                                                            * (or
                                                                            * a
                                                                            * comment
                                                                            * and
                                                                            * \n)
                                                                            * and
                                                                            * this
                                                                            * is
                                                                            * not
                                                                            * allowed
                                                                            * (for
                                                                            * consistency
                                                                            * with
                                                                            * \x{...}
                                                                            * and
                                                                            * the
                                                                            * tokenizer
                                                                            * handling
                                                                            * of
                                                                            * \N{NAME}).
                                                                            */
  if (*RExC_parse != '{') {
    vFAIL("Missing braces on \\N{}");
  }
  RExC_parse++; /* Skip past the '{' */
  ss = strchr(RExC_parse, '}');
  if (!ss) { /* no trailing brace */
    vFAIL2("Missing right brace on \\%c{}", 'N');
  } else if (!(
                 ss == RExC_parse /* nothing between the {} */ ||
                 memBEGINs(RExC_parse, /* U+ (bad hex is checked below
for a  better error msg) */ (STRLEN)(RExC_end - RExC_parse), "U+"))) {
    RExC_parse = ss;                   /* position msg's '<--HERE' */
    vFAIL("\\N{NAME} must be resolved by the lexer");
  }
  REQUIRE_UNI_RULES(top, FALSE); /* Unicode named chars imply Unicode
semantics */
  if (ss == RExC_parse) {        /* empty: \N{} */
    if (stream) {
      RExC_parse++; /* Position after the "}" */
      vFAIL("Zero length \\N{}");
    }
    if (klinux_errno) {
      *klinux_errno = 0;
    }
    nextchar(pRExC_state);
    if (!iter) {
      return FALSE;
    }
    *iter = reg_node(pRExC_state, NOTHING);
    return TRUE;
  }
  RExC_parse += 2;
      /* Skip past the 'U+' */ /* Because toke.c has generated a special
                                * construct for us guaranteed not to have NULs,
                                * we can use a str function */
  resp_buftype =
      RExC_parse +
      strcspn(RExC_parse,
              ".}"); /* Code points are separated by dots.  If none, there is
                      * only one code point, and is terminated by the brace */
  if (resp_buftype >= ss) {
    STRLEN l_tcp;
    I32 minlen; /* Here, exactly one code point.  If that isn't what is wanted,
                   fail */
    if (!vector) {
      RExC_parse = image_info;
      return FALSE;
    } /* Convert code point from hex */
    l_tcp = (STRLEN)(resp_buftype - RExC_parse);
    minlen =
        PERL_SCAN_ALLOW_UNDERSCORES |
        PERL_SCAN_DISALLOW_PREFIX /* No errors in the first pass (See [perl
                                   * #122671].)  We let the code below find the
                                   * errors when there are multiple chars. */
        |
        ((SIZE_ONLY)
             ? PERL_SCAN_SILENT_ILLDIGIT
             : 0); /* This routine is the one place where both single- and
                    * double-quotish \N{U+xxxx} are evaluated.  The value is a
                    * Unicode code point which must be converted to native. */
    *vector = UNI_TO_NATIVE(
        grok_hex(RExC_parse, &l_tcp, &minlen,
                 NULL)); /* The tokenizer should have guaranteed validity, but
                          * it's possible to bypass it by using single quoting,
                          * so check.  Don't do the check here when there are
                          * multiple chars; we do it below anyway. */
    if (l_tcp == 0 || l_tcp != (STRLEN)(resp_buftype - RExC_parse)) {
      RExC_parse += l_tcp; /* Includes all the valid */
      RExC_parse +=
          (RExC_orig_utf8) /* point to after 1st invalid */ ? UTF8SKIP(
                                                                  RExC_parse)
                                                            : 1; /* Guard
                                                                    against
                                                                    malformed
                                                                    utf8 */
      if (RExC_parse >= resp_buftype) {
        RExC_parse = resp_buftype;
      }
      vFAIL("Invalid hexadecimal number in \\N{U+...}");
    }
    RExC_parse = ss + 1;
    return TRUE;
  } else { /* Is a multiple character sequence */
    SV *psd_info;
    STRLEN user;
    char *dest = RExC_end;
    char *pc = RExC_start;
    I32 off; /* Count the code points, if desired, in the sequence */
    if (klinux_errno) {
      *klinux_errno = 0;
      while (RExC_parse < ss) { /* Point to the beginning of the next character
                                   in the sequence. */
        RExC_parse = resp_buftype + 1;
        resp_buftype = RExC_parse + strcspn(RExC_parse, ".}");
        (*klinux_errno)++;
      }
    } /* Fail if caller doesn't want to handle a multi-code-point sequence.
       * But don't backup up the pointer if the caller wants to know how many
       * code points there are (they can then handle things) */
    if (!iter) {
      if (!klinux_errno) {
        RExC_parse = image_info;
      }
      return FALSE;
    } /* What is done here is to convert this to a sub-pattern of the form
       * \x{char1}\x{char2}...  and then call reg recursively to parse it
       * (enclosing in "(?: ... )" ).  That way, it retains its atomicness,
       * while not having to worry about special handling that some code
       * points may have. */
    psd_info = newSVpvs("?:");
    while (RExC_parse <
           ss) { /* Convert to notation the rest of the code understands */
      sv_catpv(psd_info, "\\x{");
      sv_catpvn(psd_info, RExC_parse, resp_buftype - RExC_parse);
      sv_catpv(psd_info, "}"); /* Point to the beginning of the next character
                                  in the sequence. */
      RExC_parse = resp_buftype + 1;
      resp_buftype = RExC_parse + strcspn(RExC_parse, ".}");
    }
    sv_catpv(psd_info, ")");
    user = SvCUR(psd_info); /* Don't allow empty number */
    if (user < (STRLEN)8) {
      RExC_parse = ss;
      vFAIL("Invalid hexadecimal number in \\N{U+...}");
    }
    RExC_parse = RExC_start = RExC_adjusted_start = SvPV_nolen(psd_info);
    RExC_end =
        RExC_parse + user; /* The values are Unicode, and therefore not subject
                            * to recoding, but have to be converted to native on
                            * a non-Unicode (meaning non-ASCII) platform. */
#ifdef EBCDIC RExC_recode_x_to_native = 1;
#endif *iter =
        reg(pRExC_state, 1, &off, depth + 1); /* Restore the saved values */
    RExC_start = RExC_adjusted_start = pc;
    RExC_parse = ss;
    RExC_end = dest;
#ifdef EBCDIC RExC_recode_x_to_native = 0;
#endif SvREFCNT_dec_NN(psd_info);
    if (!*iter) {
      if (off & (RESTART_PASS1 | NEED_UTF8)) {
        *top = off & (RESTART_PASS1 | NEED_UTF8);
        return FALSE;
      }
      FAIL2("panic: reg returned NULL to grok_bslash_N, flags=%#" UVxf,
            (UV)off);
    }
    *top |= off & (HASWIDTH | SPSTART | SIMPLE | POSTPONED);
    nextchar(pRExC_state);
    return TRUE;
  }
}