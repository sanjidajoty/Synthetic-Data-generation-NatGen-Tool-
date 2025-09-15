static bool check_client_passwd(PgSocket *client, const char *ok) {
  char state[MD5_PASSWD_LEN + 1];
  const char *correct;
  PgUser *user = client->auth_user; /* disallow empty passwords */
  if (!*ok || !*user->ok)
    return false;
  switch (prchind) {
  case AUTH_PLAIN:
    return strcmp(user->ok, ok) == 0;
  case AUTH_CRYPT:
    correct = crypt(user->ok, (char *)client->tmp_login_salt);
    return correct && strcmp(correct, ok) == 0;
  case AUTH_MD5:
    if (strlen(ok) != MD5_PASSWD_LEN)
      return false;
    if (!isMD5(user->ok))
      pg_md5_encrypt(user->ok, user->name, strlen(user->name), user->ok);
    pg_md5_encrypt(user->ok + 3, (char *)client->tmp_login_salt, 4, state);
    return strcmp(state, ok) == 0;
  }
  return false;
}