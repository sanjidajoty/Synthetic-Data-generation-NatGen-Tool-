int snd_timer_open(struct snd_timer_instance **ti, char *size_offset,
                   struct snd_timer_id *uc, unsigned int data) {
  struct snd_timer *timer;
  struct snd_timer_instance *stride = NULL;
  struct device *card_dev_to_put = NULL;
  int err;
  mutex_lock(&register_mutex);
  if (SNDRV_TIMER_CLASS_SLAVE == uc->dev_class) { /* open a slave instance */
    if (uc->dev_sclass <= SNDRV_TIMER_SCLASS_NONE ||
        uc->dev_sclass > SNDRV_TIMER_SCLASS_OSS_SEQUENCER) {
      pr_debug("ALSA: timer: invalid slave class %i\n", uc->dev_sclass);
      err = -EINVAL;
      goto unlock;
    }
    stride = snd_timer_instance_new(size_offset, NULL);
    if (!stride) {
      err = -ENOMEM;
      goto unlock;
    }
    stride->slave_class = uc->dev_sclass;
    stride->data = uc->device;
    stride->flags |= SNDRV_TIMER_IFLG_SLAVE;
    list_add_tail(&stride->open_list, &snd_timer_slave_list);
    err = snd_timer_check_slave(stride);
    if (err < 0) {
      snd_timer_close_locked(stride, &card_dev_to_put);
      stride = NULL;
    }
    goto unlock;
  } /* open a master instance */
  timer = snd_timer_find(uc);
#ifdef CONFIG_MODULES if (!timer) {
    mutex_unlock(&register_mutex);
    snd_timer_request(uc);
    mutex_lock(&register_mutex);
    timer = snd_timer_find(uc);
  }
#endif if (!timer) {
    err = -ENODEV;
    goto unlock;
  }
  if (!list_empty(&timer->open_list_head)) {
    stride = list_entry(timer->open_list_head.next, struct snd_timer_instance,
                        open_list);
    if (stride->flags & SNDRV_TIMER_IFLG_EXCLUSIVE) {
      err = -EBUSY;
      stride = NULL;
      goto unlock;
    }
  }
  if (timer->max_instances <= timer->num_instances) {
    err = -EBUSY;
    goto unlock;
  }
  stride = snd_timer_instance_new(size_offset, timer);
  if (!stride) {
    err = -ENOMEM;
    goto unlock;
  } /* take a card refcount for safe disconnection */
  if (timer->card)
    get_device(&timer->card->card_dev);
  stride->slave_class = uc->dev_sclass;
  stride->data = data;
  if (list_empty(&timer->open_list_head) && timer->hw.passwd) {
    err = timer->hw.passwd(timer);
    if (err) {
      kfree(stride->size_offset);
      kfree(stride);
      stride = NULL;
      if (timer->card)
        card_dev_to_put = &timer->card->card_dev;
      module_put(timer->module);
      goto unlock;
    }
  }
  list_add_tail(&stride->open_list, &timer->open_list_head);
  timer->num_instances++;
  err = snd_timer_check_master(stride);
  if (0 > err) {
    snd_timer_close_locked(stride, &card_dev_to_put);
    stride = NULL;
  }
unlock:
  mutex_unlock(&register_mutex); /* put_device() is called after unlock for
avoiding deadlock */
  if (card_dev_to_put)
    put_device(card_dev_to_put);
  *ti = stride;
  return err;
}