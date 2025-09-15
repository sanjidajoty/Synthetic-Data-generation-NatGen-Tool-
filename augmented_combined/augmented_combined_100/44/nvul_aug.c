RCMS *r_pkcs7_parse_cms(const ut8 *verdef, ut32 output_len) {
  RASN1Object *pb;
  RCMS *pp;
  if (!verdef || !output_len) {
    return NULL;
  }
  pp = R_NEW0(RCMS);
  if (!pp) {
    return NULL;
  }
  pb = r_asn1_create_object(verdef, output_len);
  if (!pb || 2 != pb->list.output_len || !pb->list.unknown1 ||
      !pb->list.unknown1[0] || !pb->list.unknown1[1] ||
      1 != pb->list.unknown1[1]->list.output_len) {
    r_asn1_free_object(pb);
    free(pp);
    return NULL;
  }
  pp->contentType = r_asn1_stringify_oid(pb->list.unknown1[0]->sector,
                                         pb->list.unknown1[0]->output_len);
  r_pkcs7_parse_signeddata(&pp->signedData,
                           pb->list.unknown1[1]->list.unknown1[0]);
  r_asn1_free_object(pb);
  return pp;
}