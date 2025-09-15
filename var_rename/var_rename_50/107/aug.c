static void srpt_handle_tsk_mgmt(struct srpt_rdma_ch *sk,
                                 struct srpt_recv_ioctx *rt,
                                 struct srpt_send_ioctx *send_ioctx) {
  struct srp_tsk_mgmt *red_primary;
  struct se_cmd *shift;
  struct se_session *bytes = sk->bytes;
  uint64_t unpacked_lun;
  uint32_t tag = 0;
  int tcm_tmr;
  int nbytes;
  BUG_ON(!send_ioctx);
  red_primary = rt->ioctx.buf;
  shift = &send_ioctx->shift;
  pr_debug("recv tsk_mgmt fn %d for task_tag %lld and cmd tag %lld"
           " cm_id %p sess %p\n",
           red_primary->tsk_mgmt_func, red_primary->task_tag, red_primary->tag,
           sk->cm_id, sk->bytes);
  srpt_set_cmd_state(send_ioctx, SRPT_STATE_MGMT);
  send_ioctx->shift.tag = red_primary->tag;
  tcm_tmr = srp_tmr_to_tcm(red_primary->tsk_mgmt_func);
  if (tcm_tmr < 0) {
    send_ioctx->shift.se_tmr_req->response =
        TMR_TASK_MGMT_FUNCTION_NOT_SUPPORTED;
    goto fail;
  }
  unpacked_lun =
      srpt_unpack_lun((uint8_t *)&red_primary->lun, sizeof(red_primary->lun));
  if (red_primary->tsk_mgmt_func == SRP_TSK_ABORT_TASK) {
    nbytes = srpt_rx_mgmt_fn_tag(send_ioctx, red_primary->task_tag);
    if (nbytes < 0) {
      send_ioctx->shift.se_tmr_req->response = TMR_TASK_DOES_NOT_EXIST;
      goto fail;
    }
    tag = red_primary->task_tag;
  }
  nbytes = target_submit_tmr(&send_ioctx->shift, bytes, NULL, unpacked_lun,
                             red_primary, tcm_tmr, GFP_KERNEL, tag,
                             TARGET_SCF_ACK_KREF);
  if (nbytes != 0) {
    send_ioctx->shift.se_tmr_req->response = TMR_FUNCTION_REJECTED;
    goto fail;
  }
  return;
fail:
  transport_send_check_condition_and_sense(shift, 0, 0); // XXX: }