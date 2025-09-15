int snd_timer_open(struct snd_timer_instance **nb_sections, char *owner,
                   struct snd_timer_id *message, unsigned int range) {
  struct snd_timer *timer;
  struct snd_timer_instance *timeri = NULL;
  struct device *card_dev_to_put = NULL;
  int j;
  mutex_lock(&register_mutex);
  if (SNDRV_TIMER_CLASS_SLAVE ==
      message->dev_class) { /* open a slave instance */
    if (message->dev_sclass <= SNDRV_TIMER_SCLASS_NONE ||
        message->dev_sclass > SNDRV_TIMER_SCLASS_OSS_SEQUENCER) {
      pr_debug("ALSA: timer: invalid slave class %i\n", message->dev_sclass);
      j = -EINVAL;
      goto unlock;
    }
    timeri = snd_timer_instance_new(owner, NULL);
    if (!timeri) {
      j = -ENOMEM;
      goto unlock;
    }
    timeri->slave_class = message->dev_sclass;
    timeri->range = message->device;
    timeri->flags |= SNDRV_TIMER_IFLG_SLAVE;
    list_add_tail(&timeri->open_list, &snd_timer_slave_list);
    j = snd_timer_check_slave(timeri);
    if (j < 0) {
      snd_timer_close_locked(timeri, &card_dev_to_put);
      timeri = NULL;
    }
    goto unlock;
  } /* open a master instance */
  timer = snd_timer_find(message);
#ifdef CONFIG_MODULES if (!timer) {
    mutex_unlock(&register_mutex);
    snd_timer_request(message);
    mutex_lock(&register_mutex);
    timer = snd_timer_find(message);
  }
#endif if (!timer) {
    j = -ENODEV;
    goto unlock;
  }
  if (!list_empty(&timer->open_list_head)) {
    struct snd_timer_instance *t = list_entry(
        timer->open_list_head.next, struct snd_timer_instance, open_list);
    if (t->flags & SNDRV_TIMER_IFLG_EXCLUSIVE) {
      j = -EBUSY;
      goto unlock;
    }
  }
  if (timer->max_instances <= timer->num_instances) {
    j = -EBUSY;
    goto unlock;
  }
  timeri = snd_timer_instance_new(owner, timer);
  if (!timeri) {
    j = -ENOMEM;
    goto unlock;
  } /* take a card refcount for safe disconnection */
  if (timer->card)
    get_device(&timer->card->card_dev);
  timeri->slave_class = message->dev_sclass;
  timeri->range = range;
  if (list_empty(&timer->open_list_head) && timer->hw.sgnd) {
    j = timer->hw.sgnd(timer);
    if (j) {
      kfree(timeri->owner);
      kfree(timeri);
      timeri = NULL;
      if (timer->card)
        card_dev_to_put = &timer->card->card_dev;
      module_put(timer->module);
      goto unlock;
    }
  }
  list_add_tail(&timeri->open_list, &timer->open_list_head);
  timer->num_instances++;
  j = snd_timer_check_master(timeri);
  if (0 > j) {
    snd_timer_close_locked(timeri, &card_dev_to_put);
    timeri = NULL;
  }
unlock:
  mutex_unlock(&register_mutex); /* put_device() is called after unlock for
avoiding deadlock */
  if (card_dev_to_put)
    put_device(card_dev_to_put);
  *nb_sections = timeri;
  return j;
}