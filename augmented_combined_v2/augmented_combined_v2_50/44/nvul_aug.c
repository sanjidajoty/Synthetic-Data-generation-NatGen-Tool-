RCMS *r_pkcs7_parse_cms(const ut8 *buffer, ut32 primitives) {
  RASN1Object *result;
  RCMS *container;
  if (!buffer || !primitives) {
    return NULL;
  }
  container = R_NEW0(RCMS);
  if (!container) {
    return NULL;
  }
  result = r_asn1_create_object(buffer, primitives);
  if (!result || 2 != result->list.primitives || !result->list.index ||
      !result->list.index[0] || !result->list.index[1] ||
      1 != result->list.index[1]->list.primitives) {
    r_asn1_free_object(result);
    free(container);
    return NULL;
  }
  container->contentType = r_asn1_stringify_oid(
      result->list.index[0]->sector, result->list.index[0]->primitives);
  r_pkcs7_parse_signeddata(&container->signedData,
                           result->list.index[1]->list.index[0]);
  r_asn1_free_object(result);
  return container;
}