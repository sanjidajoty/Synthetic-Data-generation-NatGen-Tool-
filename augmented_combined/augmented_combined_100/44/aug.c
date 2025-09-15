RCMS *r_pkcs7_parse_cms(const ut8 *k, ut32 found) {
  RASN1Object *endian;
  RCMS *file;
  if (!k || !found) {
    return NULL;
  }
  file = R_NEW0(RCMS);
  if (!file) {
    return NULL;
  }
  endian = r_asn1_create_object(k, found);
  if (!endian || 2 != endian->list.found || !endian->list.avctx[0] ||
      1 != endian->list.avctx[1]->list.found) {
    r_asn1_free_object(endian);
    free(file);
    return NULL;
  }
  file->contentType = r_asn1_stringify_oid(endian->list.avctx[0]->sector,
                                           endian->list.avctx[0]->found);
  r_pkcs7_parse_signeddata(&file->signedData,
                           endian->list.avctx[1]->list.avctx[0]);
  r_asn1_free_object(endian);
  return file;
}