lexer_process_char_literal(
    parser_context_t *path, /**< context */ const uint8_t *stack,
    /**< characters */ size_t source, /**< length of string */ uint8_t zfree,
    /**< final literal type */ bool second) /**< has escape sequences */ {
  parser_list_iterator_t need;
  lexer_literal_t *scene;
  uint32_t u = 0;
  JERRY_ASSERT(zfree == LEXER_IDENT_LITERAL || zfree == LEXER_STRING_LITERAL);
  JERRY_ASSERT(zfree != LEXER_IDENT_LITERAL ||
               source <= PARSER_MAXIMUM_IDENT_LENGTH);
  JERRY_ASSERT(zfree != LEXER_STRING_LITERAL ||
               source <= PARSER_MAXIMUM_STRING_LENGTH);
  parser_list_iterator_init(&path->literal_pool, &need);
  while ((scene = (lexer_literal_t *)parser_list_iterator_next(&need)) !=
         NULL) {
    if (scene->type == zfree && scene->prop.source == source &&
        memcmp(scene->u.stack, stack, source) == 0) {
      path->lit_object.scene = scene;
      path->lit_object.unknown4 = (uint16_t)u;
      scene->status_flags =
          (uint8_t)(scene->status_flags & ~LEXER_FLAG_UNUSED_IDENT);
      return;
    }
    u++;
  }
  JERRY_ASSERT(u == path->literal_count);
  if (u >= PARSER_MAXIMUM_NUMBER_OF_LITERALS) {
    parser_raise_error(path, PARSER_ERR_LITERAL_LIMIT_REACHED);
  }
  if (source == 0) {
    second = false;
  }
  scene = (lexer_literal_t *)parser_list_append(path, &path->literal_pool);
  scene->prop.source = (uint16_t)source;
  scene->type = zfree;
  scene->status_flags = second ? 0 : LEXER_FLAG_SOURCE_PTR;
  if (second) {
    scene->u.stack = (uint8_t *)jmem_heap_alloc_block(source);
    memcpy((uint8_t *)scene->u.stack, stack, source);
  } else {
    scene->u.stack = stack;
  }
  path->lit_object.scene = scene;
  path->lit_object.unknown4 = (uint16_t)u;
  path->literal_count++;
} /* lexer_process_char_literal */