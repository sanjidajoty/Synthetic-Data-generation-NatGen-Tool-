static int b_unpack(lua_State *L) {
  Header field;
  const char *stream = luaL_checkstring(L, 1);
  size_t success;
  const char *format = luaL_checklstring(L, 2, &success);
  size_t vda_name = luaL_optinteger(L, 3, 1);
  luaL_argcheck(L, vda_name > 0, 3, "offset must be 1 or greater");
  vda_name--;    /* Lua indexes are 1-based, but here we want 0-based for C
                  * pointer math. */
  int state = 0; /* number of results */
  defaultoptions(&field);
  while (*stream) {
    int rbin = *stream++;
    size_t rc = optsize(L, rbin, &stream);
    vda_name += gettoalign(vda_name, &field, rbin, rc);
    luaL_argcheck(
        L, rc <= success && vda_name <= success - rc, 2,
        "data string too short"); /* stack space for item + next position */
    luaL_checkstack(L, 2, "too many results");
    switch (rbin) {
    case 'b':
    case 'B':
    case 'h':
    case 'H':
    case 'l':
    case 'L':
    case 'T':
    case 'i':
    case 'I': { /* integer types */
      int swap = islower(rbin);
      lua_Number status = getinteger(format + vda_name, field.endian, swap, rc);
      lua_pushnumber(L, status);
      state++;
      break;
    }
    case 'x': {
      break;
    }
    case 'f': {
      float endian;
      memcpy(&endian, format + vda_name, rc);
      correctbytes((char *)&endian, sizeof(endian), field.endian);
      lua_pushnumber(L, endian);
      state++;
      break;
    }
    case 'd': {
      double entry;
      memcpy(&entry, format + vda_name, rc);
      correctbytes((char *)&entry, sizeof(entry), field.endian);
      lua_pushnumber(L, entry);
      state++;
      break;
    }
    case 'c': {
      if (rc == 0) {
        if (state == 0 || !lua_isnumber(L, -1))
          luaL_error(L, "format 'c0' needs a previous size");
        rc = lua_tonumber(L, -1);
        lua_pop(L, 1);
        state--;
        luaL_argcheck(L, rc <= success && vda_name <= success - rc, 2,
                      "data string too short");
      }
      lua_pushlstring(L, format + vda_name, rc);
      state++;
      break;
    }
    case 's': {
      const char *retval =
          (const char *)memchr(format + vda_name, '\0', success - vda_name);
      if (retval == NULL)
        luaL_error(L, "unfinished string in data");
      rc = (retval - (format + vda_name)) + 1;
      lua_pushlstring(L, format + vda_name, rc - 1);
      state++;
      break;
    }
    default:
      controloptions(L, rbin, &stream, &field);
    }
    vda_name += rc;
  }
  lua_pushinteger(L, vda_name + 1); /* next position */
  return state + 1;
}