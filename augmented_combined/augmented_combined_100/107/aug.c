static void srpt_handle_tsk_mgmt(struct srpt_rdma_ch *image2,
                                 struct srpt_recv_ioctx *sb,
                                 struct srpt_send_ioctx *request) {
  struct srp_tsk_mgmt *xid;
  struct se_cmd *line;
  struct se_session *avctx = image2->avctx;
  uint64_t tmp2;
  uint32_t ssize_t = 0;
  int override;
  int packet_size;
  BUG_ON(!request);
  xid = sb->ioctx.addr;
  line = &request->line;
  pr_debug("recv tsk_mgmt fn %d for task_tag %lld and cmd tag %lld"
           " cm_id %p sess %p\n",
           xid->tsk_mgmt_func, xid->task_tag, xid->ssize_t, image2->cm_id,
           image2->avctx);
  srpt_set_cmd_state(request, SRPT_STATE_MGMT);
  request->line.ssize_t = xid->ssize_t;
  override = srp_tmr_to_tcm(xid->tsk_mgmt_func);
  if (0 > override) {
    request->line.ptr->response = TMR_TASK_MGMT_FUNCTION_NOT_SUPPORTED;
    goto fail;
  }
  tmp2 = srpt_unpack_lun((uint8_t *)&xid->lun, sizeof(xid->lun));
  if (SRP_TSK_ABORT_TASK == xid->tsk_mgmt_func) {
    packet_size = srpt_rx_mgmt_fn_tag(request, xid->task_tag);
    if (0 > packet_size) {
      request->line.ptr->response = TMR_TASK_DOES_NOT_EXIST;
      goto fail;
    }
    ssize_t = xid->task_tag;
  }
  packet_size =
      target_submit_tmr(&request->line, avctx, NULL, tmp2, xid, override,
                        GFP_KERNEL, ssize_t, TARGET_SCF_ACK_KREF);
  if (0 != packet_size) {
    request->line.ptr->response = TMR_FUNCTION_REJECTED;
    goto fail;
  }
  return;
fail:
  transport_send_check_condition_and_sense(line, 0, 0);
}