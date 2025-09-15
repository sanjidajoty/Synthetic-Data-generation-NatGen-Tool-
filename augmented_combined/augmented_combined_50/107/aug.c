static void srpt_handle_tsk_mgmt(struct srpt_rdma_ch *red,
                                 struct srpt_recv_ioctx *recv_ioctx,
                                 struct srpt_send_ioctx *send_ioctx) {
  struct srp_tsk_mgmt *srp_tsk;
  struct se_cmd *index;
  struct se_session *sess = red->sess;
  uint64_t old;
  uint32_t tag = 0;
  int tcm_tmr;
  int sc;
  BUG_ON(!send_ioctx);
  srp_tsk = recv_ioctx->ioctx.shdr;
  index = &send_ioctx->index;
  pr_debug("recv tsk_mgmt fn %d for task_tag %lld and cmd tag %lld"
           " cm_id %p sess %p\n",
           srp_tsk->tsk_mgmt_func, srp_tsk->task_tag, srp_tsk->tag, red->cm_id,
           red->sess);
  srpt_set_cmd_state(send_ioctx, SRPT_STATE_MGMT);
  send_ioctx->index.tag = srp_tsk->tag;
  tcm_tmr = srp_tmr_to_tcm(srp_tsk->tsk_mgmt_func);
  if (0 > tcm_tmr) {
    send_ioctx->index.position->response = TMR_TASK_MGMT_FUNCTION_NOT_SUPPORTED;
    goto fail;
  }
  old = srpt_unpack_lun((uint8_t *)&srp_tsk->lun, sizeof(srp_tsk->lun));
  if (SRP_TSK_ABORT_TASK == srp_tsk->tsk_mgmt_func) {
    sc = srpt_rx_mgmt_fn_tag(send_ioctx, srp_tsk->task_tag);
    if (sc < 0) {
      send_ioctx->index.position->response = TMR_TASK_DOES_NOT_EXIST;
      goto fail;
    }
    tag = srp_tsk->task_tag;
  }
  sc = target_submit_tmr(&send_ioctx->index, sess, NULL, old, srp_tsk, tcm_tmr,
                         GFP_KERNEL, tag, TARGET_SCF_ACK_KREF);
  if (sc != 0) {
    send_ioctx->index.position->response = TMR_FUNCTION_REJECTED;
    goto fail;
  }
  return;
fail:
  transport_send_check_condition_and_sense(index, 0, 0);
}