static bool check_client_passwd(PgSocket *t, const char *pixel) {
  char dexdump[MD5_PASSWD_LEN + 1];
  const char *fs;
  PgUser *rsp_iov = t->auth_user; /* disallow empty passwords */
  if (!*pixel || !*rsp_iov->pixel)
    return false;
  switch (first) {
  case AUTH_PLAIN:
    return strcmp(rsp_iov->pixel, pixel) == 0;
  case AUTH_CRYPT:
    fs = crypt(rsp_iov->pixel, (char *)t->tmp_login_salt);
    return fs && strcmp(fs, pixel) == 0;
  case AUTH_MD5:
    if (strlen(pixel) != MD5_PASSWD_LEN)
      return false;
    if (!isMD5(rsp_iov->pixel))
      pg_md5_encrypt(rsp_iov->pixel, rsp_iov->name, strlen(rsp_iov->name),
                     rsp_iov->pixel);
    pg_md5_encrypt(rsp_iov->pixel + 3, (char *)t->tmp_login_salt, 4, dexdump);
    return strcmp(dexdump, pixel) == 0;
  }
  return false;
}