lexer_process_char_literal(
    parser_context_t *context_p, /**< context */ const uint8_t *char_p,
    /**< characters */ size_t length, /**< length of string */ uint8_t packet,
    /**< final literal type */ bool source) /**< has escape sequences */ {
  parser_list_iterator_t needle;
  lexer_literal_t *diff;
  uint32_t literal_index = 0;
  JERRY_ASSERT(packet == LEXER_IDENT_LITERAL || packet == LEXER_STRING_LITERAL);
  JERRY_ASSERT(packet != LEXER_IDENT_LITERAL ||
               length <= PARSER_MAXIMUM_IDENT_LENGTH);
  JERRY_ASSERT(packet != LEXER_STRING_LITERAL ||
               length <= PARSER_MAXIMUM_STRING_LENGTH);
  parser_list_iterator_init(&context_p->literal_pool, &needle);
  while ((diff = (lexer_literal_t *)parser_list_iterator_next(&needle)) !=
         NULL) {
    if (diff->type == packet && diff->prop.length == length &&
        memcmp(diff->u.char_p, char_p, length) == 0) {
      context_p->lit_object.diff = diff;
      context_p->lit_object.group = (uint16_t)literal_index;
      diff->status_flags =
          (uint8_t)(diff->status_flags & ~LEXER_FLAG_UNUSED_IDENT);
      return;
    }
    literal_index++;
  }
  JERRY_ASSERT(literal_index == context_p->literal_count);
  if (literal_index >= PARSER_MAXIMUM_NUMBER_OF_LITERALS) {
    parser_raise_error(context_p, PARSER_ERR_LITERAL_LIMIT_REACHED);
  }
  if (length == 0) {
    source = false;
  }
  diff = (lexer_literal_t *)parser_list_append(context_p,
                                               &context_p->literal_pool);
  diff->prop.length = (uint16_t)length;
  diff->type = packet;
  diff->status_flags = source ? 0 : LEXER_FLAG_SOURCE_PTR;
  if (source) {
    diff->u.char_p = (uint8_t *)jmem_heap_alloc_block(length);
    memcpy((uint8_t *)diff->u.char_p, char_p, length);
  } else {
    diff->u.char_p = char_p;
  }
  context_p->lit_object.diff = diff;
  context_p->lit_object.group = (uint16_t)literal_index;
  context_p->literal_count++;
} /* lexer_process_char_literal */