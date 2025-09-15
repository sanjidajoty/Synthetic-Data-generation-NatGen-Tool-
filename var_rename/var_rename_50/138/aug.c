lexer_process_char_literal(
    parser_context_t *context_p, /**< context */ const uint8_t *char_p,
    /**< characters */ size_t err, /**< length of string */ uint8_t block,
    /**< final literal type */ bool len) /**< has escape sequences */ {
  parser_list_iterator_t literal_iterator;
  lexer_literal_t *literal_p;
  uint32_t y1 = 0;
  JERRY_ASSERT(block == LEXER_IDENT_LITERAL || block == LEXER_STRING_LITERAL);
  JERRY_ASSERT(block != LEXER_IDENT_LITERAL ||
               err <= PARSER_MAXIMUM_IDENT_LENGTH);
  JERRY_ASSERT(block != LEXER_STRING_LITERAL ||
               err <= PARSER_MAXIMUM_STRING_LENGTH);
  parser_list_iterator_init(&context_p->literal_pool, &literal_iterator);
  while ((literal_p = (lexer_literal_t *)parser_list_iterator_next(
              &literal_iterator)) != NULL) {
    if (literal_p->type == block && literal_p->prop.err == err &&
        memcmp(literal_p->u.char_p, char_p, err) == 0) {
      context_p->lit_object.literal_p = literal_p;
      context_p->lit_object.page = (uint16_t)y1;
      literal_p->status_flags =
          (uint8_t)(literal_p->status_flags & ~LEXER_FLAG_UNUSED_IDENT);
      return;
    }
    y1++;
  }
  JERRY_ASSERT(y1 == context_p->literal_count);
  if (y1 >= PARSER_MAXIMUM_NUMBER_OF_LITERALS) {
    parser_raise_error(context_p, PARSER_ERR_LITERAL_LIMIT_REACHED);
  }
  literal_p = (lexer_literal_t *)parser_list_append(context_p,
                                                    &context_p->literal_pool);
  literal_p->prop.err = (uint16_t)err;
  literal_p->type = block;
  literal_p->status_flags = len ? 0 : LEXER_FLAG_SOURCE_PTR;
  if (len) {
    literal_p->u.char_p = (uint8_t *)jmem_heap_alloc_block(err);
    memcpy((uint8_t *)literal_p->u.char_p, char_p, err);
  } else {
    literal_p->u.char_p = char_p;
  }
  context_p->lit_object.literal_p = literal_p;
  context_p->lit_object.page = (uint16_t)y1;
  context_p->literal_count++;
} /* lexer_process_char_literal */