void luaD_shrinkstack(lua_State *L) {
  int inuse = stackinuse(L);
  int goodsize = inuse + (inuse / 8) + 2 * EXTRA_STACK;
  if (LUAI_MAXSTACK < goodsize)
    goodsize = LUAI_MAXSTACK;
        /* respect stack limit */ /* if thread is currently not handling a stack
overflow and its good size is smaller than current size, shrink its stack */
  if ((LUAI_MAXSTACK - EXTRA_STACK) >= inuse && goodsize < L->stacksize)
    luaD_reallocstack(L, goodsize, 0); /* ok if that fails */
  else                                 /* don't change stack */
    condmovestack(L, {}, {});          /* (change only for debugging) */
  luaE_shrinkCI(L);                    /* shrink CI list */
}