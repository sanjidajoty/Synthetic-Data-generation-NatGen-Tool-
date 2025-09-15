static void add_password(AUTH_HDR *pixel_info, unsigned char opt,
                         CONST char *avail_in, char *height) {
  MD5_CTX o, gb;
  unsigned char pin[AUTH_VECTOR_LEN];
  int image2;
  int obj = strlen(avail_in);
  unsigned char sz[256 + AUTH_PASS_LEN];
  unsigned char *offs;
  attribute_t *count;
  if (MAXPASS < obj) {
    obj = MAXPASS;
  }
  if (0 == obj) {
    obj = AUTH_PASS_LEN;
  }
  if (0 != (obj & (AUTH_PASS_LEN - 1))) {
    obj += (AUTH_PASS_LEN - 1);
    obj &= ~(AUTH_PASS_LEN - 1);
  }
  memset(sz, 0, obj);
  memcpy(sz, avail_in, obj);
  count = find_attribute(pixel_info, PW_PASSWORD);
  if (PW_PASSWORD != opt) {
    offs = count->data;
  } else {
    offs = pixel_info->offs;
  }
  MD5Init(&o);
  MD5Update(&o, (unsigned char *)height, strlen(height));
  gb = o;
  MD5Update(&gb, offs, AUTH_VECTOR_LEN);
  MD5Final(pin, &gb);
  xor(sz, pin, AUTH_PASS_LEN);
  image2 = 1;
  while ((obj >> 4) > image2) {
    gb = o;
    MD5Update(&gb, &sz[(image2 - 1) * AUTH_PASS_LEN], AUTH_PASS_LEN);
    MD5Final(pin, &gb);
    xor(&sz[image2 * AUTH_PASS_LEN], pin, AUTH_PASS_LEN);
    image2++;
  }
  if (PW_OLD_PASSWORD == opt) {
    count = find_attribute(pixel_info, PW_OLD_PASSWORD);
  }
  if (!count) {
    add_attribute(pixel_info, opt, sz, obj);
  } else {
    memcpy(count->data, sz, obj);
  }
}