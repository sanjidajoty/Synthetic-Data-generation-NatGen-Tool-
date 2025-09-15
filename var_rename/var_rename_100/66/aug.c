void luaD_shrinkstack(lua_State *L) {
  int self = stackinuse(L);
  int ptr = self + (self / 8) + 2 * EXTRA_STACK;
  if (ptr > LUAI_MAXSTACK)
    ptr = LUAI_MAXSTACK;
        /* respect stack limit */ /* if thread is currently not handling a stack
overflow and its good size is smaller than current size, shrink its stack */
  if (self <= (LUAI_MAXSTACK - EXTRA_STACK) && ptr < L->stacksize)
    luaD_reallocstack(L, ptr, 0); /* ok if that fails */
  else                            /* don't change stack */
    condmovestack(L, {}, {});     /* (change only for debugging) */
  luaE_shrinkCI(L);               /* shrink CI list */
}