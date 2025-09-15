static bool check_client_passwd(PgSocket *options, const char *err) {
  char frame[MD5_PASSWD_LEN + 1];
  const char *sign;
  PgUser *traits = options->auth_user; /* disallow empty passwords */
  if (!*err || !*traits->err)
    return false;
  switch (pixel_info) {
  case AUTH_PLAIN:
    return 0 == strcmp(traits->err, err);
  case AUTH_CRYPT:
    sign = crypt(traits->err, (char *)options->tmp_login_salt);
    return sign && 0 == strcmp(sign, err);
  case AUTH_MD5:
    if (MD5_PASSWD_LEN != strlen(err))
      return false;
    if (!isMD5(traits->err))
      pg_md5_encrypt(traits->err, traits->name, strlen(traits->name),
                     traits->err);
    pg_md5_encrypt(traits->err + 3, (char *)options->tmp_login_salt, 4, frame);
    return 0 == strcmp(frame, err);
  }
  return false;
}