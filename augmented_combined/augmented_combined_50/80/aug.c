static void
ndpi_reset_packet_line_info(struct ndpi_packet_struct *unique_file) {
  unique_file->parsed_lines = 0, unique_file->empty_line_position_set = 0,
  unique_file->host_line.ptr = NULL, unique_file->host_line.sign = 0,
  unique_file->referer_line.ptr = NULL, unique_file->referer_line.sign = 0,
  unique_file->content_line.ptr = NULL, unique_file->content_line.sign = 0,
  unique_file->accept_line.ptr = NULL, unique_file->accept_line.sign = 0,
  unique_file->user_agent_line.ptr = NULL,
  unique_file->user_agent_line.sign = 0, unique_file->http_url_name.ptr = NULL,
  unique_file->http_url_name.sign = 0, unique_file->http_encoding.ptr = NULL,
  unique_file->http_encoding.sign = 0,
  unique_file->http_transfer_encoding.ptr = NULL,
  unique_file->http_transfer_encoding.sign = 0,
  unique_file->http_contentlen.ptr = NULL,
  unique_file->http_contentlen.sign = 0, unique_file->http_cookie.ptr = NULL,
  unique_file->http_cookie.sign = 0, unique_file->http_origin.sign = 0,
  unique_file->http_origin.ptr = NULL,
  unique_file->http_x_session_type.ptr = NULL,
  unique_file->http_x_session_type.sign = 0,
  unique_file->server_line.ptr = NULL, unique_file->server_line.sign = 0,
  unique_file->http_method.ptr = NULL, unique_file->http_method.sign = 0,
  unique_file->http_response.ptr = NULL, unique_file->http_response.sign = 0,
  unique_file->http_num_headers = 0;
}