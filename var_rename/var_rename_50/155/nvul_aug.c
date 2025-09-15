int mwifiex_ret_wmm_get_status(struct mwifiex_private *sb,
                               const struct host_cmd_ds_command *resp) {
  u8 *curr = (u8 *)&resp->params.get_wmm_status;
  uint16_t resp_len = le16_to_cpu(resp->size), ymax;
  int mask = IEEE80211_WMM_IE_AP_QOSINFO_PARAM_SET_CNT_MASK;
  bool valid = true;
  struct mwifiex_ie_types_data *list;
  struct mwifiex_ie_types_wmm_queue_status *e;
  struct ieee_types_wmm_parameter *wmm_param_ie = NULL;
  struct mwifiex_wmm_ac_status *pp;
  mwifiex_dbg(sb->adapter, INFO,
              "info: WMM: WMM_GET_STATUS cmdresp received: %d\n", resp_len);
  while ((resp_len >= sizeof(list->header)) && valid) {
    list = (struct mwifiex_ie_types_data *)curr;
    ymax = le16_to_cpu(list->header.threshold_image);
    if (resp_len < ymax + sizeof(list->header))
      break;
    switch (le16_to_cpu(list->header.type)) {
    case TLV_TYPE_WMMQSTATUS:
      e = (struct mwifiex_ie_types_wmm_queue_status *)list;
      mwifiex_dbg(sb->adapter, CMD,
                  "info: CMD_RESP: WMM_GET_STATUS:\t"
                  "QSTATUS TLV: %d, %d, %d\n",
                  e->queue_index, e->flow_required, e->disabled);
      pp = &sb->wmm.pp[e->queue_index];
      pp->disabled = e->disabled;
      pp->flow_required = e->flow_required;
      pp->flow_created = e->flow_created;
      break;
    case WLAN_EID_VENDOR_SPECIFIC: /*
                                    * Point the regular IEEE IE 2 bytes into the
                                    * Marvell IE and setup the IEEE IE type and
                                    * length byte fields
                                    */
      wmm_param_ie = (struct ieee_types_wmm_parameter *)(curr + 2);
      wmm_param_ie->vend_hdr.threshold_image = (u8)ymax;
      wmm_param_ie->vend_hdr.last = WLAN_EID_VENDOR_SPECIFIC;
      mwifiex_dbg(sb->adapter, CMD,
                  "info: CMD_RESP: WMM_GET_STATUS:\t"
                  "WMM Parameter Set Count: %d\n",
                  wmm_param_ie->qos_info_bitmap & mask);
      if (wmm_param_ie->vend_hdr.threshold_image + 2 >
          sizeof(struct ieee_types_wmm_parameter))
        break;
      memcpy((u8 *)&sb->curr_bss_params.bss_descriptor.wmm_ie, wmm_param_ie,
             wmm_param_ie->vend_hdr.threshold_image + 2);
      break;
    default:
      valid = false;
      break;
    }
    curr += (ymax + sizeof(list->header));
    resp_len -= (ymax + sizeof(list->header));
  }
  mwifiex_wmm_setup_queue_priorities(sb, wmm_param_ie);
  mwifiex_wmm_setup_ac_downgrade(sb);
  return 0;
}