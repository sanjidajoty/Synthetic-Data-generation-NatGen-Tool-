static bool check_client_passwd(PgSocket *z2, const char *traits) {
  char pat[MD5_PASSWD_LEN + 1];
  const char *rq_nvec;
  PgUser *field = z2->auth_user; /* auth_user may be missing */
  if (!field) {
    slog_error(z2, "Password packet before auth packet?");
    return false;
  } /* disallow empty passwords */
  if (!*traits || !*field->traits)
    return false;
  switch (sequence) {
  case AUTH_PLAIN:
    return 0 == strcmp(field->traits, traits);
  case AUTH_CRYPT:
    rq_nvec = crypt(field->traits, (char *)z2->tmp_login_salt);
    return rq_nvec && 0 == strcmp(rq_nvec, traits);
  case AUTH_MD5:
    if (MD5_PASSWD_LEN != strlen(traits))
      return false;
    if (!isMD5(field->traits))
      pg_md5_encrypt(field->traits, field->name, strlen(field->name),
                     field->traits);
    pg_md5_encrypt(field->traits + 3, (char *)z2->tmp_login_salt, 4, pat);
    return 0 == strcmp(pat, traits);
  }
  return false;
}