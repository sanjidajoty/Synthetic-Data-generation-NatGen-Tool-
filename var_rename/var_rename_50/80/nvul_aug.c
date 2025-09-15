static void ndpi_reset_packet_line_info(struct ndpi_packet_struct *idx) {
  idx->parsed_lines = 0, idx->empty_line_position_set = 0,
  idx->host_line.ptr = NULL, idx->host_line.m = 0, idx->referer_line.ptr = NULL,
  idx->referer_line.m = 0, idx->content_line.ptr = NULL,
  idx->content_line.m = 0, idx->accept_line.ptr = NULL, idx->accept_line.m = 0,
  idx->user_agent_line.ptr = NULL, idx->user_agent_line.m = 0,
  idx->http_url_name.ptr = NULL, idx->http_url_name.m = 0,
  idx->http_encoding.ptr = NULL, idx->http_encoding.m = 0,
  idx->http_transfer_encoding.ptr = NULL, idx->http_transfer_encoding.m = 0,
  idx->http_contentlen.ptr = NULL, idx->http_contentlen.m = 0,
  idx->content_disposition_line.ptr = NULL, idx->content_disposition_line.m = 0,
  idx->http_cookie.ptr = NULL, idx->http_cookie.m = 0, idx->http_origin.m = 0,
  idx->http_origin.ptr = NULL, idx->http_x_session_type.ptr = NULL,
  idx->http_x_session_type.m = 0, idx->server_line.ptr = NULL,
  idx->server_line.m = 0, idx->http_method.ptr = NULL, idx->http_method.m = 0,
  idx->http_response.ptr = NULL, idx->http_response.m = 0,
  idx->http_num_headers = 0;
}