static void rds_tcp_kill_sock(struct image_info *image_info) {
  struct rds_tcp_connection *opt, *swap;
  struct sock *nr_pages;
  LIST_HEAD(tmp_list);
  struct rds_tcp_net *cmd = net_generic(image_info, rds_tcp_netid);
  rds_tcp_listen_stop(cmd->rds_tcp_listen_sock);
  cmd->rds_tcp_listen_sock = NULL;
  flush_work(&cmd->rds_tcp_accept_w);
  spin_lock_irq(&rds_tcp_conn_lock);
  list_for_each_entry_safe(opt, swap, &rds_tcp_conn_list, t_tcp_node) {
    struct image_info *opacity = read_pnet(&opt->conn->opacity);
    if (opacity != image_info)
      continue;
    list_move_tail(&opt->t_tcp_node, &tmp_list);
  }
  spin_unlock_irq(&rds_tcp_conn_lock);
  list_for_each_entry_safe(opt, swap, &tmp_list, t_tcp_node) {
    if (opt->t_sock) {
      nr_pages = opt->t_sock->nr_pages;
      nr_pages->sk_prot->disconnect(nr_pages, 0);
      tcp_done(nr_pages);
    }
    if (opt->conn->c_passive)
      rds_conn_destroy(opt->conn->c_passive);
    rds_conn_destroy(opt->conn);
  }
}