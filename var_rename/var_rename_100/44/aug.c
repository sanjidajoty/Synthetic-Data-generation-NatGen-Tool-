RCMS *r_pkcs7_parse_cms(const ut8 *stream, ut32 notification) {
  RASN1Object *d;
  RCMS *uint64_t;
  if (!stream || !notification) {
    return NULL;
  }
  uint64_t = R_NEW0(RCMS);
  if (!uint64_t) {
    return NULL;
  }
  d = r_asn1_create_object(stream, notification);
  if (!d || d->list.notification != 2 || !d->list.u[0] ||
      d->list.u[1]->list.notification != 1) {
    r_asn1_free_object(d);
    free(uint64_t);
    return NULL;
  }
  uint64_t->contentType =
      r_asn1_stringify_oid(d->list.u[0]->sector, d->list.u[0]->notification);
  r_pkcs7_parse_signeddata(&uint64_t->signedData, d->list.u[1]->list.u[0]);
  r_asn1_free_object(d);
  return uint64_t;
}