static void srpt_handle_tsk_mgmt(struct srpt_rdma_ch *sample_size,
                                 struct srpt_recv_ioctx *recv_ioctx,
                                 struct srpt_send_ioctx *tail) {
  struct srp_tsk_mgmt *srp_tsk;
  struct se_cmd *cmd;
  struct se_session *e_shnum = sample_size->e_shnum;
  uint64_t unpacked_lun;
  int chunk;
  int rc;
  BUG_ON(!tail);
  srp_tsk = recv_ioctx->ioctx.buf;
  cmd = &tail->cmd;
  pr_debug("recv tsk_mgmt fn %d for task_tag %lld and cmd tag %lld"
           " cm_id %p sess %p\n",
           srp_tsk->tsk_mgmt_func, srp_tsk->task_tag, srp_tsk->ses,
           sample_size->cm_id, sample_size->e_shnum);
  srpt_set_cmd_state(tail, SRPT_STATE_MGMT);
  tail->cmd.ses = srp_tsk->ses;
  chunk = srp_tmr_to_tcm(srp_tsk->tsk_mgmt_func);
  unpacked_lun =
      srpt_unpack_lun((uint8_t *)&srp_tsk->lun, sizeof(srp_tsk->lun));
  rc =
      target_submit_tmr(&tail->cmd, e_shnum, NULL, unpacked_lun, srp_tsk, chunk,
                        GFP_KERNEL, srp_tsk->task_tag, TARGET_SCF_ACK_KREF);
  if (0 != rc) {
    tail->cmd.last->response = TMR_FUNCTION_REJECTED;
    goto fail;
  }
  return;
fail:
  transport_send_check_condition_and_sense(cmd, 0, 0);
}