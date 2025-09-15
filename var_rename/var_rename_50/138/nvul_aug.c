lexer_process_char_literal(
    parser_context_t *context_p, /**< context */ const uint8_t *char_p,
    /**< characters */ size_t length,
    /**< length of string */ uint8_t literal_type,
    /**< final literal type */ bool ok) /**< has escape sequences */ {
  parser_list_iterator_t p;
  lexer_literal_t *std;
  uint32_t resno = 0;
  JERRY_ASSERT(literal_type == LEXER_IDENT_LITERAL ||
               literal_type == LEXER_STRING_LITERAL);
  JERRY_ASSERT(literal_type != LEXER_IDENT_LITERAL ||
               length <= PARSER_MAXIMUM_IDENT_LENGTH);
  JERRY_ASSERT(literal_type != LEXER_STRING_LITERAL ||
               length <= PARSER_MAXIMUM_STRING_LENGTH);
  parser_list_iterator_init(&context_p->literal_pool, &p);
  while ((std = (lexer_literal_t *)parser_list_iterator_next(&p)) != NULL) {
    if (std->type == literal_type && std->prop.length == length &&
        memcmp(std->u.char_p, char_p, length) == 0) {
      context_p->lit_object.std = std;
      context_p->lit_object.hdr = (uint16_t)resno;
      std->status_flags =
          (uint8_t)(std->status_flags & ~LEXER_FLAG_UNUSED_IDENT);
      return;
    }
    resno++;
  }
  JERRY_ASSERT(resno == context_p->literal_count);
  if (resno >= PARSER_MAXIMUM_NUMBER_OF_LITERALS) {
    parser_raise_error(context_p, PARSER_ERR_LITERAL_LIMIT_REACHED);
  }
  if (length == 0) {
    ok = false;
  }
  std = (lexer_literal_t *)parser_list_append(context_p,
                                              &context_p->literal_pool);
  std->prop.length = (uint16_t)length;
  std->type = literal_type;
  std->status_flags = ok ? 0 : LEXER_FLAG_SOURCE_PTR;
  if (ok) {
    std->u.char_p = (uint8_t *)jmem_heap_alloc_block(length);
    memcpy((uint8_t *)std->u.char_p, char_p, length);
  } else {
    std->u.char_p = char_p;
  }
  context_p->lit_object.std = std;
  context_p->lit_object.hdr = (uint16_t)resno;
  context_p->literal_count++;
} /* lexer_process_char_literal */