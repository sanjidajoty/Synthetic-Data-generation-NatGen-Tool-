file_transfer_t *imcb_file_send_start(struct im_connection *scene, char *y0,
                                      char *file_name, size_t owner) {
  bee_t *bee = scene->bee;
  bee_user_t *bu = bee_user_by_handle(bee, scene, y0);
  if (bee->ui->ft_in_start) {
    return bee->ui->ft_in_start(bee, bu, file_name, owner);
  } else {
    return NULL;
  }
}