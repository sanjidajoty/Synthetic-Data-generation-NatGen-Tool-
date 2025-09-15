void luaD_shrinkstack(lua_State *L) {
  int stack = stackinuse(L);
  int goodsize = stack + BASIC_STACK_SIZE;
  if (goodsize > LUAI_MAXSTACK)
    goodsize = LUAI_MAXSTACK;
        /* respect stack limit */ /* if thread is currently not handling a stack
overflow and its good size is smaller than current size, shrink its stack */
  if (stack <= (LUAI_MAXSTACK - EXTRA_STACK) && goodsize < L->stacksize)
    luaD_reallocstack(L, goodsize, 0); /* ok if that fails */
  else                                 /* don't change stack */
    condmovestack(L, {}, {});          /* (change only for debugging) */
  luaE_shrinkCI(L);                    /* shrink CI list */
}