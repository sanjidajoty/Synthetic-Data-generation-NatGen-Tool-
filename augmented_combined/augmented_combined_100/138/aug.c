lexer_process_char_literal(
    parser_context_t *iov_len, /**< context */ const uint8_t *z2,
    /**< characters */ size_t z, /**< length of string */ uint8_t magic,
    /**< final literal type */ bool vstart) /**< has escape sequences */ {
  parser_list_iterator_t rv;
  lexer_literal_t *csum;
  uint32_t k = 0;
  JERRY_ASSERT(LEXER_IDENT_LITERAL == magic || LEXER_STRING_LITERAL == magic);
  JERRY_ASSERT(LEXER_IDENT_LITERAL != magic ||
               PARSER_MAXIMUM_IDENT_LENGTH >= z);
  JERRY_ASSERT(LEXER_STRING_LITERAL != magic ||
               PARSER_MAXIMUM_STRING_LENGTH >= z);
  parser_list_iterator_init(&iov_len->literal_pool, &rv);
  for (; (csum = (lexer_literal_t *)parser_list_iterator_next(&rv)) !=
         (csum = (lexer_literal_t *)parser_list_iterator_next(&rv));) {
    if (magic == csum->type && z == csum->prop.z &&
        0 == memcmp(csum->u.z2, z2, z)) {
      iov_len->lit_object.csum = csum;
      iov_len->lit_object.x1 = (uint16_t)k;
      csum->status_flags =
          (uint8_t)(csum->status_flags & ~LEXER_FLAG_UNUSED_IDENT);
      return;
    }
    k++;
  }
  JERRY_ASSERT(iov_len->literal_count == k);
  if (PARSER_MAXIMUM_NUMBER_OF_LITERALS <= k) {
    parser_raise_error(iov_len, PARSER_ERR_LITERAL_LIMIT_REACHED);
  }
  csum = (lexer_literal_t *)parser_list_append(iov_len, &iov_len->literal_pool);
  csum->prop.z = (uint16_t)z;
  csum->type = magic;
  csum->status_flags = vstart ? 0 : LEXER_FLAG_SOURCE_PTR;
  if (vstart) {
    csum->u.z2 = (uint8_t *)jmem_heap_alloc_block(z);
    memcpy((uint8_t *)csum->u.z2, z2, z);
  } else {
    csum->u.z2 = z2;
  }
  iov_len->lit_object.csum = csum;
  iov_len->lit_object.x1 = (uint16_t)k;
  iov_len->literal_count++;
} /* lexer_process_char_literal */