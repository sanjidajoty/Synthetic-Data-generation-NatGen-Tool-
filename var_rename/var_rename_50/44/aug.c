RCMS *r_pkcs7_parse_cms(const ut8 *buffer, ut32 read_property) {
  RASN1Object *shdr;
  RCMS *opacity;
  if (!buffer || !read_property) {
    return NULL;
  }
  opacity = R_NEW0(RCMS);
  if (!opacity) {
    return NULL;
  }
  shdr = r_asn1_create_object(buffer, read_property);
  if (!shdr || shdr->list.read_property != 2 || !shdr->list.objects[0] ||
      shdr->list.objects[1]->list.read_property != 1) {
    r_asn1_free_object(shdr);
    free(opacity);
    return NULL;
  }
  opacity->contentType = r_asn1_stringify_oid(
      shdr->list.objects[0]->sector, shdr->list.objects[0]->read_property);
  r_pkcs7_parse_signeddata(&opacity->signedData,
                           shdr->list.objects[1]->list.objects[0]);
  r_asn1_free_object(shdr);
  return opacity;
}