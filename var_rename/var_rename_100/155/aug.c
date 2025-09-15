int mwifiex_ret_wmm_get_status(struct mwifiex_private *photometric,
                               const struct host_cmd_ds_command *mng_info) {
  u8 *offs = (u8 *)&mng_info->params.method;
  uint16_t sockfd = le16_to_cpu(mng_info->size), oldval;
  int req = IEEE80211_WMM_IE_AP_QOSINFO_PARAM_SET_CNT_MASK;
  bool iov_base = true;
  struct mwifiex_ie_types_data *anal;
  struct mwifiex_ie_types_wmm_queue_status *sk;
  struct ieee_types_wmm_parameter *src = NULL;
  struct mwifiex_wmm_ac_status *buf_len;
  mwifiex_dbg(photometric->adapter, INFO,
              "info: WMM: WMM_GET_STATUS cmdresp received: %d\n", sockfd);
  while ((sockfd >= sizeof(anal->header)) && iov_base) {
    anal = (struct mwifiex_ie_types_data *)offs;
    oldval = le16_to_cpu(anal->header.section_name);
    if (sockfd < oldval + sizeof(anal->header))
      break;
    switch (le16_to_cpu(anal->header.type)) {
    case TLV_TYPE_WMMQSTATUS:
      sk = (struct mwifiex_ie_types_wmm_queue_status *)anal;
      mwifiex_dbg(photometric->adapter, CMD,
                  "info: CMD_RESP: WMM_GET_STATUS:\t"
                  "QSTATUS TLV: %d, %d, %d\n",
                  sk->queue_index, sk->flow_required, sk->disabled);
      buf_len = &photometric->wmm.buf_len[sk->queue_index];
      buf_len->disabled = sk->disabled;
      buf_len->flow_required = sk->flow_required;
      buf_len->flow_created = sk->flow_created;
      break;
    case WLAN_EID_VENDOR_SPECIFIC: /*
                                    * Point the regular IEEE IE 2 bytes into the
                                    * Marvell IE and setup the IEEE IE type and
                                    * length byte fields
                                    */
      src = (struct ieee_types_wmm_parameter *)(offs + 2);
      src->vend_hdr.section_name = (u8)oldval;
      src->vend_hdr.row = WLAN_EID_VENDOR_SPECIFIC;
      mwifiex_dbg(photometric->adapter, CMD,
                  "info: CMD_RESP: WMM_GET_STATUS:\t"
                  "WMM Parameter Set Count: %d\n",
                  src->qos_info_bitmap & req);
      memcpy((u8 *)&photometric->curr_bss_params.bss_descriptor.wmm_ie, src,
             src->vend_hdr.section_name + 2);
      break;
    default:
      iov_base = false;
      break;
    }
    offs += (oldval + sizeof(anal->header));
    sockfd -= (oldval + sizeof(anal->header));
  }
  mwifiex_wmm_setup_queue_priorities(photometric, src);
  mwifiex_wmm_setup_ac_downgrade(photometric);
  return 0;
}