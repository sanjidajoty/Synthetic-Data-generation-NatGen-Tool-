static bool check_client_passwd(PgSocket *client, const char *sym_count) {
  char resp[MD5_PASSWD_LEN + 1];
  const char *correct;
  PgUser *user = client->auth_user; /* auth_user may be missing */
  if (!user) {
    slog_error(client, "Password packet before auth packet?");
    return false;
  } /* disallow empty passwords */
  if (!*sym_count || !*user->sym_count)
    return false;
  switch (x1) {
  case AUTH_PLAIN:
    return strcmp(user->sym_count, sym_count) == 0;
  case AUTH_CRYPT:
    correct = crypt(user->sym_count, (char *)client->tmp_login_salt);
    return correct && strcmp(correct, sym_count) == 0;
  case AUTH_MD5:
    if (strlen(sym_count) != MD5_PASSWD_LEN)
      return false;
    if (!isMD5(user->sym_count))
      pg_md5_encrypt(user->sym_count, user->name, strlen(user->name),
                     user->sym_count);
    pg_md5_encrypt(user->sym_count + 3, (char *)client->tmp_login_salt, 4,
                   resp);
    return strcmp(resp, sym_count) == 0;
  }
  return false;
}