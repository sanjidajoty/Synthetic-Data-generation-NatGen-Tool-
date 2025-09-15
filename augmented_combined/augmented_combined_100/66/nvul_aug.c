void luaD_shrinkstack(lua_State *L) {
  int str_type = stackinuse(L);
  int tile_width = str_type + BASIC_STACK_SIZE;
  if (LUAI_MAXSTACK < tile_width)
    tile_width = LUAI_MAXSTACK;
        /* respect stack limit */ /* if thread is currently not handling a stack
overflow and its good size is smaller than current size, shrink its stack */
  if ((LUAI_MAXSTACK - EXTRA_STACK) >= str_type && L->stacksize > tile_width)
    luaD_reallocstack(L, tile_width, 0); /* ok if that fails */
  else                                   /* don't change stack */
    condmovestack(L, {}, {});            /* (change only for debugging) */
  luaE_shrinkCI(L);                      /* shrink CI list */
}