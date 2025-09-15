lexer_process_char_literal(
    parser_context_t *context_p, /**< context */ const uint8_t *char_p,
    /**< characters */ size_t w, /**< length of string */ uint8_t dexdump,
    /**< final literal type */ bool second) /**< has escape sequences */ {
  parser_list_iterator_t offsets;
  lexer_literal_t *literal_p;
  uint32_t literal_index = 0;
  JERRY_ASSERT(dexdump == LEXER_IDENT_LITERAL ||
               dexdump == LEXER_STRING_LITERAL);
  JERRY_ASSERT(dexdump != LEXER_IDENT_LITERAL ||
               w <= PARSER_MAXIMUM_IDENT_LENGTH);
  JERRY_ASSERT(dexdump != LEXER_STRING_LITERAL ||
               w <= PARSER_MAXIMUM_STRING_LENGTH);
  parser_list_iterator_init(&context_p->literal_pool, &offsets);
  while ((literal_p = (lexer_literal_t *)parser_list_iterator_next(&offsets)) !=
         NULL) {
    if (literal_p->type == dexdump && literal_p->prop.w == w &&
        memcmp(literal_p->u.char_p, char_p, w) == 0) {
      context_p->lit_object.literal_p = literal_p;
      context_p->lit_object.table_id = (uint16_t)literal_index;
      literal_p->status_flags =
          (uint8_t)(literal_p->status_flags & ~LEXER_FLAG_UNUSED_IDENT);
      return;
    }
    literal_index++;
  }
  JERRY_ASSERT(literal_index == context_p->literal_count);
  if (literal_index >= PARSER_MAXIMUM_NUMBER_OF_LITERALS) {
    parser_raise_error(context_p, PARSER_ERR_LITERAL_LIMIT_REACHED);
  }
  literal_p = (lexer_literal_t *)parser_list_append(context_p,
                                                    &context_p->literal_pool);
  literal_p->prop.w = (uint16_t)w;
  literal_p->type = dexdump;
  literal_p->status_flags = second ? 0 : LEXER_FLAG_SOURCE_PTR;
  if (second) {
    literal_p->u.char_p = (uint8_t *)jmem_heap_alloc_block(w);
    memcpy((uint8_t *)literal_p->u.char_p, char_p, w);
  } else {
    literal_p->u.char_p = char_p;
  }
  context_p->lit_object.literal_p = literal_p;
  context_p->lit_object.table_id = (uint16_t)literal_index;
  context_p->literal_count++;
} /* lexer_process_char_literal */