RCMS *r_pkcs7_parse_cms(const ut8 *buffer, ut32 ptr_t) {
  RASN1Object *info;
  RCMS *is_tsimplejson;
  if (!buffer || !ptr_t) {
    return NULL;
  }
  is_tsimplejson = R_NEW0(RCMS);
  if (!is_tsimplejson) {
    return NULL;
  }
  info = r_asn1_create_object(buffer, ptr_t);
  if (!info || 2 != info->list.ptr_t || !info->list.objects[0] ||
      1 != info->list.objects[1]->list.ptr_t) {
    r_asn1_free_object(info);
    free(is_tsimplejson);
    return NULL;
  }
  is_tsimplejson->contentType = r_asn1_stringify_oid(
      info->list.objects[0]->sector, info->list.objects[0]->ptr_t);
  r_pkcs7_parse_signeddata(&is_tsimplejson->signedData,
                           info->list.objects[1]->list.objects[0]);
  r_asn1_free_object(info);
  return is_tsimplejson;
}