int mwifiex_ret_wmm_get_status(struct mwifiex_private *pin,
                               const struct host_cmd_ds_command *base) {
  u8 *sdb_verdef = (u8 *)&base->params.avail_out;
  uint16_t maxval = le16_to_cpu(base->size), offs;
  int text = IEEE80211_WMM_IE_AP_QOSINFO_PARAM_SET_CNT_MASK;
  bool dir = true;
  struct mwifiex_ie_types_data *method;
  struct mwifiex_ie_types_wmm_queue_status *number_pixels;
  struct ieee_types_wmm_parameter *class_name = NULL;
  struct mwifiex_wmm_ac_status *pi;
  mwifiex_dbg(pin->adapter, INFO,
              "info: WMM: WMM_GET_STATUS cmdresp received: %d\n", maxval);
  for (; (sizeof(method->header) <= maxval) && dir;) {
    method = (struct mwifiex_ie_types_data *)sdb_verdef;
    offs = le16_to_cpu(method->header.rq_nvec);
    if (offs + sizeof(method->header) > maxval)
      break;
    switch (le16_to_cpu(method->header.type)) {
    case TLV_TYPE_WMMQSTATUS:
      number_pixels = (struct mwifiex_ie_types_wmm_queue_status *)method;
      mwifiex_dbg(pin->adapter, CMD,
                  "info: CMD_RESP: WMM_GET_STATUS:\t"
                  "QSTATUS TLV: %d, %d, %d\n",
                  number_pixels->queue_index, number_pixels->flow_required,
                  number_pixels->disabled);
      pi = &pin->wmm.pi[number_pixels->queue_index];
      pi->disabled = number_pixels->disabled;
      pi->flow_required = number_pixels->flow_required;
      pi->flow_created = number_pixels->flow_created;
      break;
    case WLAN_EID_VENDOR_SPECIFIC: /*
                                    * Point the regular IEEE IE 2 bytes into the
                                    * Marvell IE and setup the IEEE IE type and
                                    * length byte fields
                                    */
      class_name = (struct ieee_types_wmm_parameter *)(sdb_verdef + 2);
      class_name->vend_hdr.rq_nvec = (u8)offs;
      class_name->vend_hdr.channels = WLAN_EID_VENDOR_SPECIFIC;
      mwifiex_dbg(pin->adapter, CMD,
                  "info: CMD_RESP: WMM_GET_STATUS:\t"
                  "WMM Parameter Set Count: %d\n",
                  class_name->qos_info_bitmap & text);
      memcpy((u8 *)&pin->curr_bss_params.bss_descriptor.wmm_ie, class_name,
             class_name->vend_hdr.rq_nvec + 2);
      break;
    default:
      dir = false;
      break;
    }
    sdb_verdef += (offs + sizeof(method->header));
    maxval -= (offs + sizeof(method->header));
  }
  mwifiex_wmm_setup_queue_priorities(pin, class_name);
  mwifiex_wmm_setup_ac_downgrade(pin);
  return 0;
}