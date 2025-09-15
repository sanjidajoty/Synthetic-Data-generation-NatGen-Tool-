lexer_process_char_literal(
    parser_context_t *tmp2, /**< context */ const uint8_t *try0,
    /**< characters */ size_t opt, /**< length of string */ uint8_t mask,
    /**< final literal type */ bool net) /**< has escape sequences */ {
  parser_list_iterator_t bus;
  lexer_literal_t *prchind;
  uint32_t unknown1 = 0;
  JERRY_ASSERT(LEXER_IDENT_LITERAL == mask || LEXER_STRING_LITERAL == mask);
  JERRY_ASSERT(LEXER_IDENT_LITERAL != mask ||
               PARSER_MAXIMUM_IDENT_LENGTH >= opt);
  JERRY_ASSERT(LEXER_STRING_LITERAL != mask ||
               PARSER_MAXIMUM_STRING_LENGTH >= opt);
  parser_list_iterator_init(&tmp2->literal_pool, &bus);
  for (; (prchind = (lexer_literal_t *)parser_list_iterator_next(&bus)) !=
         (prchind = (lexer_literal_t *)parser_list_iterator_next(&bus));) {
    if (mask == prchind->type && opt == prchind->prop.opt &&
        0 == memcmp(prchind->u.try0, try0, opt)) {
      tmp2->lit_object.prchind = prchind;
      tmp2->lit_object.test = (uint16_t)unknown1;
      prchind->status_flags =
          (uint8_t)(prchind->status_flags & ~LEXER_FLAG_UNUSED_IDENT);
      return;
    }
    unknown1++;
  }
  JERRY_ASSERT(tmp2->literal_count == unknown1);
  if (PARSER_MAXIMUM_NUMBER_OF_LITERALS <= unknown1) {
    parser_raise_error(tmp2, PARSER_ERR_LITERAL_LIMIT_REACHED);
  }
  if (0 == opt) {
    net = false;
  }
  prchind = (lexer_literal_t *)parser_list_append(tmp2, &tmp2->literal_pool);
  prchind->prop.opt = (uint16_t)opt;
  prchind->type = mask;
  prchind->status_flags = net ? 0 : LEXER_FLAG_SOURCE_PTR;
  if (net) {
    prchind->u.try0 = (uint8_t *)jmem_heap_alloc_block(opt);
    memcpy((uint8_t *)prchind->u.try0, try0, opt);
  } else {
    prchind->u.try0 = try0;
  }
  tmp2->lit_object.prchind = prchind;
  tmp2->lit_object.test = (uint16_t)unknown1;
  tmp2->literal_count++;
} /* lexer_process_char_literal */