RCMS *r_pkcs7_parse_cms(const ut8 *hdr, ut32 faddr) {
  RASN1Object *data;
  RCMS *current_drive;
  if (!hdr || !faddr) {
    return NULL;
  }
  current_drive = R_NEW0(RCMS);
  if (!current_drive) {
    return NULL;
  }
  data = r_asn1_create_object(hdr, faddr);
  if (!data || 2 != data->list.faddr || !data->list.iova[0] ||
      1 != data->list.iova[1]->list.faddr) {
    r_asn1_free_object(data);
    free(current_drive);
    return NULL;
  }
  current_drive->contentType = r_asn1_stringify_oid(data->list.iova[0]->sector,
                                                    data->list.iova[0]->faddr);
  r_pkcs7_parse_signeddata(&current_drive->signedData,
                           data->list.iova[1]->list.iova[0]);
  r_asn1_free_object(data);
  return current_drive;
}