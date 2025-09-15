static void srpt_handle_tsk_mgmt(struct srpt_rdma_ch *next_out,
                                 struct srpt_recv_ioctx *gamma,
                                 struct srpt_send_ioctx *rec) {
  struct srp_tsk_mgmt *p;
  struct se_cmd *__user;
  struct se_session *dest = next_out->dest;
  uint64_t anal;
  int col;
  int second;
  BUG_ON(!rec);
  p = gamma->ioctx.ptr;
  __user = &rec->__user;
  pr_debug("recv tsk_mgmt fn %d for task_tag %lld and cmd tag %lld"
           " cm_id %p sess %p\n",
           p->tsk_mgmt_func, p->task_tag, p->hdr, next_out->cm_id,
           next_out->dest);
  srpt_set_cmd_state(rec, SRPT_STATE_MGMT);
  rec->__user.hdr = p->hdr;
  col = srp_tmr_to_tcm(p->tsk_mgmt_func);
  anal = srpt_unpack_lun((uint8_t *)&p->lun, sizeof(p->lun));
  second = target_submit_tmr(&rec->__user, dest, NULL, anal, p, col, GFP_KERNEL,
                             p->task_tag, TARGET_SCF_ACK_KREF);
  if (0 != second) {
    rec->__user.desc->response = TMR_FUNCTION_REJECTED;
    goto fail;
  }
  return;
fail:
  transport_send_check_condition_and_sense(__user, 0, 0);
}