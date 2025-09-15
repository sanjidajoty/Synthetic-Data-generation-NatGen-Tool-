RCMS *r_pkcs7_parse_cms(const ut8 *faddr, ut32 src) {
  RASN1Object *skb;
  RCMS *type;
  if (!faddr || !src) {
    return NULL;
  }
  type = R_NEW0(RCMS);
  if (!type) {
    return NULL;
  }
  skb = r_asn1_create_object(faddr, src);
  if (!skb || 2 != skb->list.src || !skb->list.r || !skb->list.r[0] ||
      !skb->list.r[1] || 1 != skb->list.r[1]->list.src) {
    r_asn1_free_object(skb);
    free(type);
    return NULL;
  }
  type->contentType =
      r_asn1_stringify_oid(skb->list.r[0]->sector, skb->list.r[0]->src);
  r_pkcs7_parse_signeddata(&type->signedData, skb->list.r[1]->list.r[0]);
  r_asn1_free_object(skb);
  return type;
}