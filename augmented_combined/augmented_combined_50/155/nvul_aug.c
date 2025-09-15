int mwifiex_ret_wmm_get_status(struct mwifiex_private *pb,
                               const struct host_cmd_ds_command *resp) {
  u8 *name_len = (u8 *)&resp->params.photometric;
  uint16_t resp_len = le16_to_cpu(resp->size), subtype;
  int mask = IEEE80211_WMM_IE_AP_QOSINFO_PARAM_SET_CNT_MASK;
  bool fs = true;
  struct mwifiex_ie_types_data *tlv_hdr;
  struct mwifiex_ie_types_wmm_queue_status *tlv_wmm_qstatus;
  struct ieee_types_wmm_parameter *wmm_param_ie = NULL;
  struct mwifiex_wmm_ac_status *node;
  mwifiex_dbg(pb->adapter, INFO,
              "info: WMM: WMM_GET_STATUS cmdresp received: %d\n", resp_len);
  for (; (sizeof(tlv_hdr->header) <= resp_len) && fs;) {
    tlv_hdr = (struct mwifiex_ie_types_data *)name_len;
    subtype = le16_to_cpu(tlv_hdr->header.size_t);
    if (subtype + sizeof(tlv_hdr->header) > resp_len)
      break;
    switch (le16_to_cpu(tlv_hdr->header.type)) {
    case TLV_TYPE_WMMQSTATUS:
      tlv_wmm_qstatus = (struct mwifiex_ie_types_wmm_queue_status *)tlv_hdr;
      mwifiex_dbg(pb->adapter, CMD,
                  "info: CMD_RESP: WMM_GET_STATUS:\t"
                  "QSTATUS TLV: %d, %d, %d\n",
                  tlv_wmm_qstatus->queue_index, tlv_wmm_qstatus->flow_required,
                  tlv_wmm_qstatus->disabled);
      node = &pb->wmm.node[tlv_wmm_qstatus->queue_index];
      node->disabled = tlv_wmm_qstatus->disabled;
      node->flow_required = tlv_wmm_qstatus->flow_required;
      node->flow_created = tlv_wmm_qstatus->flow_created;
      break;
    case WLAN_EID_VENDOR_SPECIFIC: /*
                                    * Point the regular IEEE IE 2 bytes into the
                                    * Marvell IE and setup the IEEE IE type and
                                    * length byte fields
                                    */
      wmm_param_ie = (struct ieee_types_wmm_parameter *)(name_len + 2);
      wmm_param_ie->vend_hdr.size_t = (u8)subtype;
      wmm_param_ie->vend_hdr.element_id = WLAN_EID_VENDOR_SPECIFIC;
      mwifiex_dbg(pb->adapter, CMD,
                  "info: CMD_RESP: WMM_GET_STATUS:\t"
                  "WMM Parameter Set Count: %d\n",
                  wmm_param_ie->qos_info_bitmap & mask);
      if (wmm_param_ie->vend_hdr.size_t + 2 >
          sizeof(struct ieee_types_wmm_parameter))
        break;
      memcpy((u8 *)&pb->curr_bss_params.bss_descriptor.wmm_ie, wmm_param_ie,
             wmm_param_ie->vend_hdr.size_t + 2);
      break;
    default:
      fs = false;
      break;
    }
    name_len += (subtype + sizeof(tlv_hdr->header));
    resp_len -= (subtype + sizeof(tlv_hdr->header));
  }
  mwifiex_wmm_setup_queue_priorities(pb, wmm_param_ie);
  mwifiex_wmm_setup_ac_downgrade(pb);
  return 0;
}