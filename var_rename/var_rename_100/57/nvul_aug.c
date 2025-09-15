static bool check_client_passwd(PgSocket *p, const char *one) {
  char out_size[MD5_PASSWD_LEN + 1];
  const char *opaque;
  PgUser *scan = p->auth_user; /* auth_user may be missing */
  if (!scan) {
    slog_error(p, "Password packet before auth packet?");
    return false;
  } /* disallow empty passwords */
  if (!*one || !*scan->one)
    return false;
  switch (e) {
  case AUTH_PLAIN:
    return strcmp(scan->one, one) == 0;
  case AUTH_CRYPT:
    opaque = crypt(scan->one, (char *)p->tmp_login_salt);
    return opaque && strcmp(opaque, one) == 0;
  case AUTH_MD5:
    if (strlen(one) != MD5_PASSWD_LEN)
      return false;
    if (!isMD5(scan->one))
      pg_md5_encrypt(scan->one, scan->name, strlen(scan->name), scan->one);
    pg_md5_encrypt(scan->one + 3, (char *)p->tmp_login_salt, 4, out_size);
    return strcmp(out_size, one) == 0;
  }
  return false;
}