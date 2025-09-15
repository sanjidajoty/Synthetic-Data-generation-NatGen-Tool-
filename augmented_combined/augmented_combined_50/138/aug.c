lexer_process_char_literal(
    parser_context_t *indexes, /**< context */ const uint8_t *level,
    /**< characters */ size_t node,
    /**< length of string */ uint8_t literal_type,
    /**< final literal type */ bool has_escape) /**< has escape sequences */ {
  parser_list_iterator_t pixel_value;
  lexer_literal_t *avpkt;
  uint32_t literal_index = 0;
  JERRY_ASSERT(LEXER_IDENT_LITERAL == literal_type ||
               LEXER_STRING_LITERAL == literal_type);
  JERRY_ASSERT(LEXER_IDENT_LITERAL != literal_type ||
               node <= PARSER_MAXIMUM_IDENT_LENGTH);
  JERRY_ASSERT(literal_type != LEXER_STRING_LITERAL ||
               node <= PARSER_MAXIMUM_STRING_LENGTH);
  parser_list_iterator_init(&indexes->literal_pool, &pixel_value);
  for (;
       (avpkt = (lexer_literal_t *)parser_list_iterator_next(&pixel_value)) !=
       (avpkt = (lexer_literal_t *)parser_list_iterator_next(&pixel_value));) {
    if (avpkt->type == literal_type && avpkt->prop.node == node &&
        memcmp(avpkt->u.level, level, node) == 0) {
      indexes->lit_object.avpkt = avpkt;
      indexes->lit_object.index = (uint16_t)literal_index;
      avpkt->status_flags =
          (uint8_t)(avpkt->status_flags & ~LEXER_FLAG_UNUSED_IDENT);
      return;
    }
    literal_index++;
  }
  JERRY_ASSERT(indexes->literal_count == literal_index);
  if (PARSER_MAXIMUM_NUMBER_OF_LITERALS <= literal_index) {
    parser_raise_error(indexes, PARSER_ERR_LITERAL_LIMIT_REACHED);
  }
  avpkt =
      (lexer_literal_t *)parser_list_append(indexes, &indexes->literal_pool);
  avpkt->prop.node = (uint16_t)node;
  avpkt->type = literal_type;
  avpkt->status_flags = has_escape ? 0 : LEXER_FLAG_SOURCE_PTR;
  if (has_escape) {
    avpkt->u.level = (uint8_t *)jmem_heap_alloc_block(node);
    memcpy((uint8_t *)avpkt->u.level, level, node);
  } else {
    avpkt->u.level = level;
  }
  indexes->lit_object.avpkt = avpkt;
  indexes->lit_object.index = (uint16_t)literal_index;
  indexes->literal_count++;
} /* lexer_process_char_literal */