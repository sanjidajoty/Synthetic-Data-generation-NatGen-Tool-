lexer_process_char_literal(
    parser_context_t *nr_pages, /**< context */ const uint8_t *photometric,
    /**< characters */ size_t ldblk, /**< length of string */ uint8_t pos,
    /**< final literal type */ bool tiff) /**< has escape sequences */ {
  parser_list_iterator_t ss;
  lexer_literal_t *mm;
  uint32_t width = 0;
  JERRY_ASSERT(pos == LEXER_IDENT_LITERAL || pos == LEXER_STRING_LITERAL);
  JERRY_ASSERT(pos != LEXER_IDENT_LITERAL ||
               ldblk <= PARSER_MAXIMUM_IDENT_LENGTH);
  JERRY_ASSERT(pos != LEXER_STRING_LITERAL ||
               ldblk <= PARSER_MAXIMUM_STRING_LENGTH);
  parser_list_iterator_init(&nr_pages->literal_pool, &ss);
  while ((mm = (lexer_literal_t *)parser_list_iterator_next(&ss)) != NULL) {
    if (mm->type == pos && mm->prop.ldblk == ldblk &&
        memcmp(mm->u.photometric, photometric, ldblk) == 0) {
      nr_pages->lit_object.mm = mm;
      nr_pages->lit_object.verdef = (uint16_t)width;
      mm->status_flags = (uint8_t)(mm->status_flags & ~LEXER_FLAG_UNUSED_IDENT);
      return;
    }
    width++;
  }
  JERRY_ASSERT(width == nr_pages->literal_count);
  if (width >= PARSER_MAXIMUM_NUMBER_OF_LITERALS) {
    parser_raise_error(nr_pages, PARSER_ERR_LITERAL_LIMIT_REACHED);
  }
  mm = (lexer_literal_t *)parser_list_append(nr_pages, &nr_pages->literal_pool);
  mm->prop.ldblk = (uint16_t)ldblk;
  mm->type = pos;
  mm->status_flags = tiff ? 0 : LEXER_FLAG_SOURCE_PTR;
  if (tiff) {
    mm->u.photometric = (uint8_t *)jmem_heap_alloc_block(ldblk);
    memcpy((uint8_t *)mm->u.photometric, photometric, ldblk);
  } else {
    mm->u.photometric = photometric;
  }
  nr_pages->lit_object.mm = mm;
  nr_pages->lit_object.verdef = (uint16_t)width;
  nr_pages->literal_count++;
} /* lexer_process_char_literal */