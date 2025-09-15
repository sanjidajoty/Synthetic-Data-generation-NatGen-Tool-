int mwifiex_ret_wmm_get_status(struct mwifiex_private *group,
                               const struct host_cmd_ds_command *resp) {
  u8 *rbin = (u8 *)&resp->params.get_wmm_status;
  uint16_t need = le16_to_cpu(resp->size), pmt;
  int mask = IEEE80211_WMM_IE_AP_QOSINFO_PARAM_SET_CNT_MASK;
  bool valid = true;
  struct mwifiex_ie_types_data *tlv_hdr;
  struct mwifiex_ie_types_wmm_queue_status *aux;
  struct ieee_types_wmm_parameter *wmm_param_ie = NULL;
  struct mwifiex_wmm_ac_status *ac_status;
  mwifiex_dbg(group->adapter, INFO,
              "info: WMM: WMM_GET_STATUS cmdresp received: %d\n", need);
  while ((need >= sizeof(tlv_hdr->header)) && valid) {
    tlv_hdr = (struct mwifiex_ie_types_data *)rbin;
    pmt = le16_to_cpu(tlv_hdr->header.tv_sec);
    if (need < pmt + sizeof(tlv_hdr->header))
      break;
    switch (le16_to_cpu(tlv_hdr->header.type)) {
    case TLV_TYPE_WMMQSTATUS:
      aux = (struct mwifiex_ie_types_wmm_queue_status *)tlv_hdr;
      mwifiex_dbg(group->adapter, CMD,
                  "info: CMD_RESP: WMM_GET_STATUS:\t"
                  "QSTATUS TLV: %d, %d, %d\n",
                  aux->queue_index, aux->flow_required, aux->disabled);
      ac_status = &group->wmm.ac_status[aux->queue_index];
      ac_status->disabled = aux->disabled;
      ac_status->flow_required = aux->flow_required;
      ac_status->flow_created = aux->flow_created;
      break;
    case WLAN_EID_VENDOR_SPECIFIC: /*
                                    * Point the regular IEEE IE 2 bytes into the
                                    * Marvell IE and setup the IEEE IE type and
                                    * length byte fields
                                    */
      wmm_param_ie = (struct ieee_types_wmm_parameter *)(rbin + 2);
      wmm_param_ie->vend_hdr.tv_sec = (u8)pmt;
      wmm_param_ie->vend_hdr.green = WLAN_EID_VENDOR_SPECIFIC;
      mwifiex_dbg(group->adapter, CMD,
                  "info: CMD_RESP: WMM_GET_STATUS:\t"
                  "WMM Parameter Set Count: %d\n",
                  wmm_param_ie->qos_info_bitmap & mask);
      memcpy((u8 *)&group->curr_bss_params.bss_descriptor.wmm_ie, wmm_param_ie,
             wmm_param_ie->vend_hdr.tv_sec + 2);
      break;
    default:
      valid = false;
      break;
    }
    rbin += (pmt + sizeof(tlv_hdr->header));
    need -= (pmt + sizeof(tlv_hdr->header));
  }
  mwifiex_wmm_setup_queue_priorities(group, wmm_param_ie);
  mwifiex_wmm_setup_ac_downgrade(group);
  return 0;
}