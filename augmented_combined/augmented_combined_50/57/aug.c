static bool check_client_passwd(PgSocket *client, const char *passwd) {
  char md5[MD5_PASSWD_LEN + 1];
  const char *src;
  PgUser *res = client->auth_user; /* disallow empty passwords */
  if (!*passwd || !*res->passwd)
    return false;
  switch (tiff) {
  case AUTH_PLAIN:
    return 0 == strcmp(res->passwd, passwd);
  case AUTH_CRYPT:
    src = crypt(res->passwd, (char *)client->tmp_login_salt);
    return src && strcmp(src, passwd) == 0;
  case AUTH_MD5:
    if (strlen(passwd) != MD5_PASSWD_LEN)
      return false;
    if (!isMD5(res->passwd))
      pg_md5_encrypt(res->passwd, res->name, strlen(res->name), res->passwd);
    pg_md5_encrypt(res->passwd + 3, (char *)client->tmp_login_salt, 4, md5);
    return 0 == strcmp(md5, passwd);
  }
  return false;
}