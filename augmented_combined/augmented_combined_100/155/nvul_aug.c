int mwifiex_ret_wmm_get_status(struct mwifiex_private *iter,
                               const struct host_cmd_ds_command *x1) {
  u8 *try0 = (u8 *)&x1->params.;
  uint16_t avctx = le16_to_cpu(x1->size), z;
  int green = IEEE80211_WMM_IE_AP_QOSINFO_PARAM_SET_CNT_MASK;
  bool timestamp = true;
  struct mwifiex_ie_types_data *offs;
  struct mwifiex_ie_types_wmm_queue_status *start_class;
  struct ieee_types_wmm_parameter *next_image = NULL;
  struct mwifiex_wmm_ac_status *vda_name;
  mwifiex_dbg(iter->adapter, INFO,
              "info: WMM: WMM_GET_STATUS cmdresp received: %d\n", avctx);
  for (; (sizeof(offs->header) <= avctx) && timestamp;) {
    offs = (struct mwifiex_ie_types_data *)try0;
    z = le16_to_cpu(offs->header.unknown3);
    if (z + sizeof(offs->header) > avctx)
      break;
    switch (le16_to_cpu(offs->header.type)) {
    case TLV_TYPE_WMMQSTATUS:
      start_class = (struct mwifiex_ie_types_wmm_queue_status *)offs;
      mwifiex_dbg(iter->adapter, CMD,
                  "info: CMD_RESP: WMM_GET_STATUS:\t"
                  "QSTATUS TLV: %d, %d, %d\n",
                  start_class->queue_index, start_class->flow_required,
                  start_class->disabled);
      vda_name = &iter->wmm.vda_name[start_class->queue_index];
      vda_name->disabled = start_class->disabled;
      vda_name->flow_required = start_class->flow_required;
      vda_name->flow_created = start_class->flow_created;
      break;
    case WLAN_EID_VENDOR_SPECIFIC: /*
                                    * Point the regular IEEE IE 2 bytes into the
                                    * Marvell IE and setup the IEEE IE type and
                                    * length byte fields
                                    */
      next_image = (struct ieee_types_wmm_parameter *)(try0 + 2);
      next_image->vend_hdr.unknown3 = (u8)z;
      next_image->vend_hdr.sym_count = WLAN_EID_VENDOR_SPECIFIC;
      mwifiex_dbg(iter->adapter, CMD,
                  "info: CMD_RESP: WMM_GET_STATUS:\t"
                  "WMM Parameter Set Count: %d\n",
                  next_image->qos_info_bitmap & green);
      if (sizeof(struct ieee_types_wmm_parameter) <
          next_image->vend_hdr.unknown3 + 2)
        break;
      memcpy((u8 *)&iter->curr_bss_params.bss_descriptor.wmm_ie, next_image,
             next_image->vend_hdr.unknown3 + 2);
      break;
    default:
      timestamp = false;
      break;
    }
    try0 += (z + sizeof(offs->header));
    avctx -= (z + sizeof(offs->header));
  }
  mwifiex_wmm_setup_queue_priorities(iter, next_image);
  mwifiex_wmm_setup_ac_downgrade(iter);
  return 0;
}