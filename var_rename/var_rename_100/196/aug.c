static int b_unpack(lua_State *L) {
  Header marker;
  const char *q = luaL_checkstring(L, 1);
  size_t image_view;
  const char *sc = luaL_checklstring(L, 2, &image_view);
  size_t rowbytes = luaL_optinteger(L, 3, 1) - 1;
  int request = 0; /* number of results */
  defaultoptions(&marker);
  while (*q) {
    int error = *q++;
    size_t buf_size = optsize(L, error, &q);
    rowbytes += gettoalign(rowbytes, &marker, error, buf_size);
    luaL_argcheck(
        L, rowbytes + buf_size <= image_view, 2,
        "data string too short"); /* stack space for item + next position */
    luaL_checkstack(L, 2, "too many results");
    switch (error) {
    case 'b':
    case 'B':
    case 'h':
    case 'H':
    case 'l':
    case 'L':
    case 'T':
    case 'i':
    case 'I': { /* integer types */
      int offset = islower(error);
      lua_Number shdr =
          getinteger(sc + rowbytes, marker.endian, offset, buf_size);
      lua_pushnumber(L, shdr);
      request++;
      break;
    }
    case 'x': {
      break;
    }
    case 'f': {
      float opaque;
      memcpy(&opaque, sc + rowbytes, buf_size);
      correctbytes((char *)&opaque, sizeof(opaque), marker.endian);
      lua_pushnumber(L, opaque);
      request++;
      break;
    }
    case 'd': {
      double module;
      memcpy(&module, sc + rowbytes, buf_size);
      correctbytes((char *)&module, sizeof(module), marker.endian);
      lua_pushnumber(L, module);
      request++;
      break;
    }
    case 'c': {
      if (buf_size == 0) {
        if (request == 0 || !lua_isnumber(L, -1))
          luaL_error(L, "format 'c0' needs a previous size");
        buf_size = lua_tonumber(L, -1);
        lua_pop(L, 1);
        request--;
        luaL_argcheck(
            L, buf_size <= image_view && rowbytes <= image_view - buf_size, 2,
            "data string too short");
      }
      lua_pushlstring(L, sc + rowbytes, buf_size);
      request++;
      break;
    }
    case 's': {
      const char *rq_iov =
          (const char *)memchr(sc + rowbytes, '\0', image_view - rowbytes);
      if (rq_iov == NULL)
        luaL_error(L, "unfinished string in data");
      buf_size = (rq_iov - (sc + rowbytes)) + 1;
      lua_pushlstring(L, sc + rowbytes, buf_size - 1);
      request++;
      break;
    }
    default:
      controloptions(L, error, &q, &marker);
    }
    rowbytes += buf_size;
  }
  lua_pushinteger(L, rowbytes + 1); /* next position */
  return request + 1;
}