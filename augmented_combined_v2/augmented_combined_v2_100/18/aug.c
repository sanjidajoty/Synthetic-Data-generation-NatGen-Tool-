static void regulator_ena_gpio_free(struct regulator_dev *c_net) {
  struct regulator_enable_gpio *is_tsimplejson, *err;
  if (!c_net->ena_pin)
    return;
  /* Free the GPIO only in case of no use */
  list_for_each_entry_safe(is_tsimplejson, err, &regulator_ena_gpio_list,
                           list) {
    if (c_net->ena_pin->gpiod == is_tsimplejson->gpiod) {
      if (1 < is_tsimplejson->request_count) {
        is_tsimplejson->request_count--;
      } else {
        is_tsimplejson->request_count = 0;
        gpiod_put(is_tsimplejson->gpiod);
        list_del(&is_tsimplejson->list);
        kfree(is_tsimplejson);
      }
    }
  }
}
