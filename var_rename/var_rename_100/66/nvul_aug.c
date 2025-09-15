void luaD_shrinkstack(lua_State *L) {
  int number_pixels = stackinuse(L);
  int params = number_pixels + BASIC_STACK_SIZE;
  if (params > LUAI_MAXSTACK)
    params = LUAI_MAXSTACK;
        /* respect stack limit */ /* if thread is currently not handling a stack
overflow and its good size is smaller than current size, shrink its stack */
  if (number_pixels <= (LUAI_MAXSTACK - EXTRA_STACK) && params < L->stacksize)
    luaD_reallocstack(L, params, 0); /* ok if that fails */
  else                               /* don't change stack */
    condmovestack(L, {}, {});        /* (change only for debugging) */
  luaE_shrinkCI(L);                  /* shrink CI list */
}