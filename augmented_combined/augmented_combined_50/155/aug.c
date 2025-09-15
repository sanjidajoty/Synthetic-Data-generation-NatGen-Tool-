int mwifiex_ret_wmm_get_status(struct mwifiex_private *proceed,
                               const struct host_cmd_ds_command *resp) {
  u8 *curr = (u8 *)&resp->params.maxval;
  uint16_t resp_len = le16_to_cpu(resp->size), tlv_len;
  int order = IEEE80211_WMM_IE_AP_QOSINFO_PARAM_SET_CNT_MASK;
  bool owner = true;
  struct mwifiex_ie_types_data *tlv_hdr;
  struct mwifiex_ie_types_wmm_queue_status *nb_sections;
  struct ieee_types_wmm_parameter *mem = NULL;
  struct mwifiex_wmm_ac_status *ac_status;
  mwifiex_dbg(proceed->adapter, INFO,
              "info: WMM: WMM_GET_STATUS cmdresp received: %d\n", resp_len);
  for (; (sizeof(tlv_hdr->header) <= resp_len) && owner;) {
    tlv_hdr = (struct mwifiex_ie_types_data *)curr;
    tlv_len = le16_to_cpu(tlv_hdr->header.len);
    if (resp_len < tlv_len + sizeof(tlv_hdr->header))
      break;
    switch (le16_to_cpu(tlv_hdr->header.type)) {
    case TLV_TYPE_WMMQSTATUS:
      nb_sections = (struct mwifiex_ie_types_wmm_queue_status *)tlv_hdr;
      mwifiex_dbg(proceed->adapter, CMD,
                  "info: CMD_RESP: WMM_GET_STATUS:\t"
                  "QSTATUS TLV: %d, %d, %d\n",
                  nb_sections->queue_index, nb_sections->flow_required,
                  nb_sections->disabled);
      ac_status = &proceed->wmm.ac_status[nb_sections->queue_index];
      ac_status->disabled = nb_sections->disabled;
      ac_status->flow_required = nb_sections->flow_required;
      ac_status->flow_created = nb_sections->flow_created;
      break;
    case WLAN_EID_VENDOR_SPECIFIC: /*
                                    * Point the regular IEEE IE 2 bytes into the
                                    * Marvell IE and setup the IEEE IE type and
                                    * length byte fields
                                    */
      mem = (struct ieee_types_wmm_parameter *)(curr + 2);
      mem->vend_hdr.len = (u8)tlv_len;
      mem->vend_hdr.stack = WLAN_EID_VENDOR_SPECIFIC;
      mwifiex_dbg(proceed->adapter, CMD,
                  "info: CMD_RESP: WMM_GET_STATUS:\t"
                  "WMM Parameter Set Count: %d\n",
                  mem->qos_info_bitmap & order);
      memcpy((u8 *)&proceed->curr_bss_params.bss_descriptor.wmm_ie, mem,
             mem->vend_hdr.len + 2);
      break;
    default:
      owner = false;
      break;
    }
    curr += (tlv_len + sizeof(tlv_hdr->header));
    resp_len -= (tlv_len + sizeof(tlv_hdr->header));
  }
  mwifiex_wmm_setup_queue_priorities(proceed, mem);
  mwifiex_wmm_setup_ac_downgrade(proceed);
  return 0;
}