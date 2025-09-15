lexer_process_char_literal(
    parser_context_t *depth, /**< context */ const uint8_t *min,
    /**< characters */ size_t pool, /**< length of string */ uint8_t need,
    /**< final literal type */ bool offs) /**< has escape sequences */ {
  parser_list_iterator_t f;
  lexer_literal_t *entries;
  uint32_t white_point = 0;
  JERRY_ASSERT(need == LEXER_IDENT_LITERAL || need == LEXER_STRING_LITERAL);
  JERRY_ASSERT(need != LEXER_IDENT_LITERAL ||
               pool <= PARSER_MAXIMUM_IDENT_LENGTH);
  JERRY_ASSERT(need != LEXER_STRING_LITERAL ||
               pool <= PARSER_MAXIMUM_STRING_LENGTH);
  parser_list_iterator_init(&depth->literal_pool, &f);
  while ((entries = (lexer_literal_t *)parser_list_iterator_next(&f)) != NULL) {
    if (entries->type == need && entries->prop.pool == pool &&
        memcmp(entries->u.min, min, pool) == 0) {
      depth->lit_object.entries = entries;
      depth->lit_object.buf = (uint16_t)white_point;
      entries->status_flags =
          (uint8_t)(entries->status_flags & ~LEXER_FLAG_UNUSED_IDENT);
      return;
    }
    white_point++;
  }
  JERRY_ASSERT(white_point == depth->literal_count);
  if (white_point >= PARSER_MAXIMUM_NUMBER_OF_LITERALS) {
    parser_raise_error(depth, PARSER_ERR_LITERAL_LIMIT_REACHED);
  }
  entries = (lexer_literal_t *)parser_list_append(depth, &depth->literal_pool);
  entries->prop.pool = (uint16_t)pool;
  entries->type = need;
  entries->status_flags = offs ? 0 : LEXER_FLAG_SOURCE_PTR;
  if (offs) {
    entries->u.min = (uint8_t *)jmem_heap_alloc_block(pool);
    memcpy((uint8_t *)entries->u.min, min, pool);
  } else {
    entries->u.min = min;
  }
  depth->lit_object.entries = entries;
  depth->lit_object.buf = (uint16_t)white_point;
  depth->literal_count++;
} /* lexer_process_char_literal */