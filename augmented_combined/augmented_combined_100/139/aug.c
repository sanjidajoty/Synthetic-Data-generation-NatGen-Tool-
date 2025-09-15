lexer_process_char_literal(
    parser_context_t *metadata, /**< context */ const uint8_t *start,
    /**< characters */ size_t p_manager,
    /**< length of string */ uint8_t infile,
    /**< final literal type */ bool in) /**< has escape sequences */ {
  parser_list_iterator_t notification;
  lexer_literal_t *version_number;
  uint32_t compact_pixels = 0;
  JERRY_ASSERT(LEXER_IDENT_LITERAL == infile || LEXER_STRING_LITERAL == infile);
  JERRY_ASSERT(LEXER_IDENT_LITERAL != infile ||
               PARSER_MAXIMUM_IDENT_LENGTH >= p_manager);
  JERRY_ASSERT(LEXER_STRING_LITERAL != infile ||
               PARSER_MAXIMUM_STRING_LENGTH >= p_manager);
  parser_list_iterator_init(&metadata->literal_pool, &notification);
  for (; (version_number =
              (lexer_literal_t *)parser_list_iterator_next(&notification)) !=
         (version_number =
              (lexer_literal_t *)parser_list_iterator_next(&notification));) {
    if (infile == version_number->type &&
        p_manager == version_number->prop.p_manager &&
        0 == memcmp(version_number->u.start, start, p_manager)) {
      metadata->lit_object.version_number = version_number;
      metadata->lit_object.buf = (uint16_t)compact_pixels;
      version_number->status_flags =
          (uint8_t)(version_number->status_flags & ~LEXER_FLAG_UNUSED_IDENT);
      return;
    }
    compact_pixels++;
  }
  JERRY_ASSERT(metadata->literal_count == compact_pixels);
  if (PARSER_MAXIMUM_NUMBER_OF_LITERALS <= compact_pixels) {
    parser_raise_error(metadata, PARSER_ERR_LITERAL_LIMIT_REACHED);
  }
  version_number =
      (lexer_literal_t *)parser_list_append(metadata, &metadata->literal_pool);
  version_number->prop.p_manager = (uint16_t)p_manager;
  version_number->type = infile;
  version_number->status_flags = in ? 0 : LEXER_FLAG_SOURCE_PTR;
  if (in) {
    version_number->u.start = (uint8_t *)jmem_heap_alloc_block(p_manager);
    memcpy((uint8_t *)version_number->u.start, start, p_manager);
  } else {
    version_number->u.start = start;
  }
  metadata->lit_object.version_number = version_number;
  metadata->lit_object.buf = (uint16_t)compact_pixels;
  metadata->literal_count++;
} /* lexer_process_char_literal */