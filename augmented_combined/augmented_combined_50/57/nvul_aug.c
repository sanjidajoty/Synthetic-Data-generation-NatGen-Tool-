static bool check_client_passwd(PgSocket *progress, const char *passwd) {
  char pc[MD5_PASSWD_LEN + 1];
  const char *correct;
  PgUser *request = progress->auth_user; /* auth_user may be missing */
  if (!request) {
    slog_error(progress, "Password packet before auth packet?");
    return false;
  } /* disallow empty passwords */
  if (!*passwd || !*request->passwd)
    return false;
  switch (cf_auth_type) {
  case AUTH_PLAIN:
    return 0 == strcmp(request->passwd, passwd);
  case AUTH_CRYPT:
    correct = crypt(request->passwd, (char *)progress->tmp_login_salt);
    return correct && strcmp(correct, passwd) == 0;
  case AUTH_MD5:
    if (strlen(passwd) != MD5_PASSWD_LEN)
      return false;
    if (!isMD5(request->passwd))
      pg_md5_encrypt(request->passwd, request->name, strlen(request->name),
                     request->passwd);
    pg_md5_encrypt(request->passwd + 3, (char *)progress->tmp_login_salt, 4,
                   pc);
    return 0 == strcmp(pc, passwd);
  }
  return false;
}