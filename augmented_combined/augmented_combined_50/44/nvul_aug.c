RCMS *r_pkcs7_parse_cms(const ut8 *tiff, ut32 length) {
  RASN1Object *object;
  RCMS *compact_pixels;
  if (!tiff || !length) {
    return NULL;
  }
  compact_pixels = R_NEW0(RCMS);
  if (!compact_pixels) {
    return NULL;
  }
  object = r_asn1_create_object(tiff, length);
  if (!object || object->list.length != 2 || !object->list.timestamp ||
      !object->list.timestamp[0] || !object->list.timestamp[1] ||
      1 != object->list.timestamp[1]->list.length) {
    r_asn1_free_object(object);
    free(compact_pixels);
    return NULL;
  }
  compact_pixels->contentType = r_asn1_stringify_oid(
      object->list.timestamp[0]->sector, object->list.timestamp[0]->length);
  r_pkcs7_parse_signeddata(&compact_pixels->signedData,
                           object->list.timestamp[1]->list.timestamp[0]);
  r_asn1_free_object(object);
  return compact_pixels;
}