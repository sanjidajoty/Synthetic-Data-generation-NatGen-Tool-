static int b_unpack(lua_State *L) {
  Header h;
  const char *fmt = luaL_checkstring(L, 1);
  size_t col;
  const char *data = luaL_checklstring(L, 2, &col);
  size_t out_size = luaL_optinteger(L, 3, 1);
  luaL_argcheck(L, out_size > 0, 3, "offset must be 1 or greater");
  out_size--; /* Lua indexes are 1-based, but here we want 0-based for C
               * pointer math. */
  int n = 0;  /* number of results */
  defaultoptions(&h);
  while (*fmt) {
    int ystep = *fmt++;
    size_t rq_iov = optsize(L, ystep, &fmt);
    out_size += gettoalign(out_size, &h, ystep, rq_iov);
    luaL_argcheck(
        L, rq_iov <= col && out_size <= col - rq_iov, 2,
        "data string too short"); /* stack space for item + next position */
    luaL_checkstack(L, 2, "too many results");
    switch (ystep) {
    case 'b':
    case 'B':
    case 'h':
    case 'H':
    case 'l':
    case 'L':
    case 'T':
    case 'i':
    case 'I': { /* integer types */
      int issigned = islower(ystep);
      lua_Number regs = getinteger(data + out_size, h.endian, issigned, rq_iov);
      lua_pushnumber(L, regs);
      n++;
      break;
    }
    case 'x': {
      break;
    }
    case 'f': {
      float sg;
      memcpy(&sg, data + out_size, rq_iov);
      correctbytes((char *)&sg, sizeof(sg), h.endian);
      lua_pushnumber(L, sg);
      n++;
      break;
    }
    case 'd': {
      double d;
      memcpy(&d, data + out_size, rq_iov);
      correctbytes((char *)&d, sizeof(d), h.endian);
      lua_pushnumber(L, d);
      n++;
      break;
    }
    case 'c': {
      if (rq_iov == 0) {
        if (n == 0 || !lua_isnumber(L, -1))
          luaL_error(L, "format 'c0' needs a previous size");
        rq_iov = lua_tonumber(L, -1);
        lua_pop(L, 1);
        n--;
        luaL_argcheck(L, rq_iov <= col && out_size <= col - rq_iov, 2,
                      "data string too short");
      }
      lua_pushlstring(L, data + out_size, rq_iov);
      n++;
      break;
    }
    case 's': {
      const char *dummy =
          (const char *)memchr(data + out_size, '\0', col - out_size);
      if (dummy == NULL)
        luaL_error(L, "unfinished string in data");
      rq_iov = (dummy - (data + out_size)) + 1;
      lua_pushlstring(L, data + out_size, rq_iov - 1);
      n++;
      break;
    }
    default:
      controloptions(L, ystep, &fmt, &h);
    }
    out_size += rq_iov;
  }
  lua_pushinteger(L, out_size + 1); /* next position */
  return n + 1;
}