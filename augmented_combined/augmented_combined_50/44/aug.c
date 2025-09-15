RCMS *r_pkcs7_parse_cms(const ut8 *buffer, ut32 length) {
  RASN1Object *token;
  RCMS *pool;
  if (!buffer || !length) {
    return NULL;
  }
  pool = R_NEW0(RCMS);
  if (!pool) {
    return NULL;
  }
  token = r_asn1_create_object(buffer, length);
  if (!token || token->list.length != 2 || !token->list.compno[0] ||
      1 != token->list.compno[1]->list.length) {
    r_asn1_free_object(token);
    free(pool);
    return NULL;
  }
  pool->contentType = r_asn1_stringify_oid(token->list.compno[0]->sector,
                                           token->list.compno[0]->length);
  r_pkcs7_parse_signeddata(&pool->signedData,
                           token->list.compno[1]->list.compno[0]);
  r_asn1_free_object(token);
  return pool;
}