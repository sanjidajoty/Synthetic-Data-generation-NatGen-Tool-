lexer_process_char_literal(
    parser_context_t *u, /**< context */ const uint8_t *to,
    /**< characters */ size_t tiff, /**< length of string */ uint8_t source,
    /**< final literal type */ bool sdb) /**< has escape sequences */ {
  parser_list_iterator_t buf_size;
  lexer_literal_t *name;
  uint32_t section = 0;
  JERRY_ASSERT(source == LEXER_IDENT_LITERAL || source == LEXER_STRING_LITERAL);
  JERRY_ASSERT(source != LEXER_IDENT_LITERAL ||
               tiff <= PARSER_MAXIMUM_IDENT_LENGTH);
  JERRY_ASSERT(source != LEXER_STRING_LITERAL ||
               tiff <= PARSER_MAXIMUM_STRING_LENGTH);
  parser_list_iterator_init(&u->literal_pool, &buf_size);
  while ((name = (lexer_literal_t *)parser_list_iterator_next(&buf_size)) !=
         NULL) {
    if (name->type == source && name->prop.tiff == tiff &&
        memcmp(name->u.to, to, tiff) == 0) {
      u->lit_object.name = name;
      u->lit_object.tmp2 = (uint16_t)section;
      name->status_flags =
          (uint8_t)(name->status_flags & ~LEXER_FLAG_UNUSED_IDENT);
      return;
    }
    section++;
  }
  JERRY_ASSERT(section == u->literal_count);
  if (section >= PARSER_MAXIMUM_NUMBER_OF_LITERALS) {
    parser_raise_error(u, PARSER_ERR_LITERAL_LIMIT_REACHED);
  }
  if (tiff == 0) {
    sdb = false;
  }
  name = (lexer_literal_t *)parser_list_append(u, &u->literal_pool);
  name->prop.tiff = (uint16_t)tiff;
  name->type = source;
  name->status_flags = sdb ? 0 : LEXER_FLAG_SOURCE_PTR;
  if (sdb) {
    name->u.to = (uint8_t *)jmem_heap_alloc_block(tiff);
    memcpy((uint8_t *)name->u.to, to, tiff);
  } else {
    name->u.to = to;
  }
  u->lit_object.name = name;
  u->lit_object.tmp2 = (uint16_t)section;
  u->literal_count++;
} /* lexer_process_char_literal */