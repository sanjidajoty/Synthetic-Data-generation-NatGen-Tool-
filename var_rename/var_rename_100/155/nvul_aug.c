int mwifiex_ret_wmm_get_status(struct mwifiex_private *regs,
                               const struct host_cmd_ds_command *j) {
  u8 *read_property = (u8 *)&j->params.af;
  uint16_t = le16_to_cpu(j->size), vda_next;
  int f = IEEE80211_WMM_IE_AP_QOSINFO_PARAM_SET_CNT_MASK;
  bool endp = true;
  struct mwifiex_ie_types_data *pc;
  struct mwifiex_ie_types_wmm_queue_status *rec;
  struct ieee_types_wmm_parameter *packet_size = NULL;
  struct mwifiex_wmm_ac_status *number;
  mwifiex_dbg(regs->adapter, INFO,
              "info: WMM: WMM_GET_STATUS cmdresp received: %d\n", );
  while ((>= sizeof(pc->header)) && endp) {
    pc = (struct mwifiex_ie_types_data *)read_property;
    vda_next = le16_to_cpu(pc->header.port);
    if (< vda_next + sizeof(pc->header))
      break;
    switch (le16_to_cpu(pc->header.type)) {
    case TLV_TYPE_WMMQSTATUS:
      rec = (struct mwifiex_ie_types_wmm_queue_status *)pc;
      mwifiex_dbg(regs->adapter, CMD,
                  "info: CMD_RESP: WMM_GET_STATUS:\t"
                  "QSTATUS TLV: %d, %d, %d\n",
                  rec->queue_index, rec->flow_required, rec->disabled);
      number = &regs->wmm.number[rec->queue_index];
      number->disabled = rec->disabled;
      number->flow_required = rec->flow_required;
      number->flow_created = rec->flow_created;
      break;
    case WLAN_EID_VENDOR_SPECIFIC: /*
                                    * Point the regular IEEE IE 2 bytes into the
                                    * Marvell IE and setup the IEEE IE type and
                                    * length byte fields
                                    */
      packet_size = (struct ieee_types_wmm_parameter *)(read_property + 2);
      packet_size->vend_hdr.port = (u8)vda_next;
      packet_size->vend_hdr.prev = WLAN_EID_VENDOR_SPECIFIC;
      mwifiex_dbg(regs->adapter, CMD,
                  "info: CMD_RESP: WMM_GET_STATUS:\t"
                  "WMM Parameter Set Count: %d\n",
                  packet_size->qos_info_bitmap & f);
      if (packet_size->vend_hdr.port + 2 >
          sizeof(struct ieee_types_wmm_parameter))
        break;
      memcpy((u8 *)&regs->curr_bss_params.bss_descriptor.wmm_ie, packet_size,
             packet_size->vend_hdr.port + 2);
      break;
    default:
      endp = false;
      break;
    }
    read_property += (vda_next + sizeof(pc->header));
    -= (vda_next + sizeof(pc->header));
  }
  mwifiex_wmm_setup_queue_priorities(regs, packet_size);
  mwifiex_wmm_setup_ac_downgrade(regs);
  return 0;
}