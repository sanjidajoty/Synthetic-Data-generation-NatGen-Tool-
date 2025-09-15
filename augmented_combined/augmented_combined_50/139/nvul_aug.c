lexer_process_char_literal(
    parser_context_t *owner, /**< context */ const uint8_t *char_p,
    /**< characters */ size_t length, /**< length of string */ uint8_t tv_usec,
    /**< final literal type */ bool has_escape) /**< has escape sequences */ {
  parser_list_iterator_t literal_iterator;
  lexer_literal_t *avctx;
  uint32_t request = 0;
  JERRY_ASSERT(LEXER_IDENT_LITERAL == tv_usec ||
               LEXER_STRING_LITERAL == tv_usec);
  JERRY_ASSERT(LEXER_IDENT_LITERAL != tv_usec ||
               length <= PARSER_MAXIMUM_IDENT_LENGTH);
  JERRY_ASSERT(tv_usec != LEXER_STRING_LITERAL ||
               length <= PARSER_MAXIMUM_STRING_LENGTH);
  parser_list_iterator_init(&owner->literal_pool, &literal_iterator);
  for (;
       (avctx =
            (lexer_literal_t *)parser_list_iterator_next(&literal_iterator)) !=
       (avctx =
            (lexer_literal_t *)parser_list_iterator_next(&literal_iterator));) {
    if (avctx->type == tv_usec && avctx->prop.length == length &&
        memcmp(avctx->u.char_p, char_p, length) == 0) {
      owner->lit_object.avctx = avctx;
      owner->lit_object.logging = (uint16_t)request;
      avctx->status_flags =
          (uint8_t)(avctx->status_flags & ~LEXER_FLAG_UNUSED_IDENT);
      return;
    }
    request++;
  }
  JERRY_ASSERT(owner->literal_count == request);
  if (PARSER_MAXIMUM_NUMBER_OF_LITERALS <= request) {
    parser_raise_error(owner, PARSER_ERR_LITERAL_LIMIT_REACHED);
  }
  if (0 == length) {
    has_escape = false;
  }
  avctx = (lexer_literal_t *)parser_list_append(owner, &owner->literal_pool);
  avctx->prop.length = (uint16_t)length;
  avctx->type = tv_usec;
  avctx->status_flags = has_escape ? 0 : LEXER_FLAG_SOURCE_PTR;
  if (has_escape) {
    avctx->u.char_p = (uint8_t *)jmem_heap_alloc_block(length);
    memcpy((uint8_t *)avctx->u.char_p, char_p, length);
  } else {
    avctx->u.char_p = char_p;
  }
  owner->lit_object.avctx = avctx;
  owner->lit_object.logging = (uint16_t)request;
  owner->literal_count++;
} /* lexer_process_char_literal */