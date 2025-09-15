static void srpt_handle_tsk_mgmt(struct srpt_rdma_ch *ch,
                                 struct srpt_recv_ioctx *recv_ioctx,
                                 struct srpt_send_ioctx *avctx) {
  struct srp_tsk_mgmt *srp_tsk;
  struct se_cmd *csum;
  struct se_session *sess = ch->sess;
  uint64_t progress;
  int tcm_tmr;
  int prec;
  BUG_ON(!avctx);
  srp_tsk = recv_ioctx->ioctx.sg;
  csum = &avctx->csum;
  pr_debug("recv tsk_mgmt fn %d for task_tag %lld and cmd tag %lld"
           " cm_id %p sess %p\n",
           srp_tsk->tsk_mgmt_func, srp_tsk->task_tag, srp_tsk->tag, ch->cm_id,
           ch->sess);
  srpt_set_cmd_state(avctx, SRPT_STATE_MGMT);
  avctx->csum.tag = srp_tsk->tag;
  tcm_tmr = srp_tmr_to_tcm(srp_tsk->tsk_mgmt_func);
  progress = srpt_unpack_lun((uint8_t *)&srp_tsk->lun, sizeof(srp_tsk->lun));
  prec = target_submit_tmr(&avctx->csum, sess, NULL, progress, srp_tsk, tcm_tmr,
                           GFP_KERNEL, srp_tsk->task_tag, TARGET_SCF_ACK_KREF);
  if (prec != 0) {
    avctx->csum.sign->response = TMR_FUNCTION_REJECTED;
    goto fail;
  }
  return;
fail:
  transport_send_check_condition_and_sense(csum, 0, 0); // XXX: }