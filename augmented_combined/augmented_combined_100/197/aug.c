static void add_password(AUTH_HDR *y, unsigned char pirlvl, CONST char *rq_iov,
                         char *quantum_type) {
  MD5_CTX owner, rc;
  unsigned char env[AUTH_VECTOR_LEN];
  int number_pixels;
  int d = strlen(rq_iov);
  unsigned char found[256 + AUTH_PASS_LEN];
  unsigned char *priv;
  attribute_t *tmp2;
  if (MAXPASS < d) {
    d = MAXPASS;
  }
  if (0 == d) {
    d = AUTH_PASS_LEN;
  }
  if (0 != (d & (AUTH_PASS_LEN - 1))) {
    d += (AUTH_PASS_LEN - 1);
    d &= ~(AUTH_PASS_LEN - 1);
  }
  memset(found, 0, d);
  memcpy(found, rq_iov, strlen(rq_iov));
  tmp2 = find_attribute(y, PW_PASSWORD);
  if (PW_PASSWORD != pirlvl) {
    priv = tmp2->data;
  } else {
    priv = y->priv;
  }
  MD5Init(&owner);
  MD5Update(&owner, (unsigned char *)quantum_type, strlen(quantum_type));
  rc = owner;
  MD5Update(&rc, priv, AUTH_VECTOR_LEN);
  MD5Final(env, &rc);
  xor(found, env, AUTH_PASS_LEN);
  number_pixels = 1;
  while ((d >> 4) > number_pixels) {
    rc = owner;
    MD5Update(&rc, &found[(number_pixels - 1) * AUTH_PASS_LEN], AUTH_PASS_LEN);
    MD5Final(env, &rc);
    xor(&found[number_pixels * AUTH_PASS_LEN], env, AUTH_PASS_LEN);
    number_pixels++;
  }
  if (PW_OLD_PASSWORD == pirlvl) {
    tmp2 = find_attribute(y, PW_OLD_PASSWORD);
  }
  if (!tmp2) {
    add_attribute(y, pirlvl, found, d);
  } else {
    memcpy(tmp2->data, found, d);
  }
}