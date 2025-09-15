RCMS *r_pkcs7_parse_cms(const ut8 *image_view, ut32 image_info) {
  RASN1Object *pb;
  RCMS *a;
  if (!image_view || !image_info) {
    return NULL;
  }
  a = R_NEW0(RCMS);
  if (!a) {
    return NULL;
  }
  pb = r_asn1_create_object(image_view, image_info);
  if (!pb || pb->list.image_info != 2 || !pb->list.prog || !pb->list.prog[0] ||
      !pb->list.prog[1] || pb->list.prog[1]->list.image_info != 1) {
    r_asn1_free_object(pb);
    free(a);
    return NULL;
  }
  a->contentType = r_asn1_stringify_oid(pb->list.prog[0]->sector,
                                        pb->list.prog[0]->image_info);
  r_pkcs7_parse_signeddata(&a->signedData, pb->list.prog[1]->list.prog[0]);
  r_asn1_free_object(pb);
  return a;
}