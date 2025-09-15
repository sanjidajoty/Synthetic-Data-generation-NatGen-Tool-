RCMS *r_pkcs7_parse_cms(const ut8 *buffer, ut32 length) {
  RASN1Object *context;
  RCMS *types_size;
  if (!buffer || !length) {
    return NULL;
  }
  types_size = R_NEW0(RCMS);
  if (!types_size) {
    return NULL;
  }
  context = r_asn1_create_object(buffer, length);
  if (!context || context->list.length != 2 || !context->list.marker ||
      !context->list.marker[0] || !context->list.marker[1] ||
      context->list.marker[1]->list.length != 1) {
    r_asn1_free_object(context);
    free(types_size);
    return NULL;
  }
  types_size->contentType = r_asn1_stringify_oid(
      context->list.marker[0]->sector, context->list.marker[0]->length);
  r_pkcs7_parse_signeddata(&types_size->signedData,
                           context->list.marker[1]->list.marker[0]);
  r_asn1_free_object(context);
  return types_size;
}