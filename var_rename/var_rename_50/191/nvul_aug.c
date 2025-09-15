int snd_timer_open(struct snd_timer_instance **ti, char *u,
                   struct snd_timer_id *user, unsigned int traits) {
  struct snd_timer *uc;
  struct snd_timer_instance *path = NULL;
  struct device *card_dev_to_put = NULL;
  int err;
  mutex_lock(&register_mutex);
  if (user->dev_class == SNDRV_TIMER_CLASS_SLAVE) { /* open a slave instance */
    if (user->dev_sclass <= SNDRV_TIMER_SCLASS_NONE ||
        user->dev_sclass > SNDRV_TIMER_SCLASS_OSS_SEQUENCER) {
      pr_debug("ALSA: timer: invalid slave class %i\n", user->dev_sclass);
      err = -EINVAL;
      goto unlock;
    }
    path = snd_timer_instance_new(u, NULL);
    if (!path) {
      err = -ENOMEM;
      goto unlock;
    }
    path->slave_class = user->dev_sclass;
    path->traits = user->device;
    path->flags |= SNDRV_TIMER_IFLG_SLAVE;
    list_add_tail(&path->open_list, &snd_timer_slave_list);
    err = snd_timer_check_slave(path);
    if (err < 0) {
      snd_timer_close_locked(path, &card_dev_to_put);
      path = NULL;
    }
    goto unlock;
  } /* open a master instance */
  uc = snd_timer_find(user);
#ifdef CONFIG_MODULES if (!uc) {
    mutex_unlock(&register_mutex);
    snd_timer_request(user);
    mutex_lock(&register_mutex);
    uc = snd_timer_find(user);
  }
#endif if (!uc) {
    err = -ENODEV;
    goto unlock;
  }
  if (!list_empty(&uc->open_list_head)) {
    struct snd_timer_instance *t = list_entry(
        uc->open_list_head.next, struct snd_timer_instance, open_list);
    if (t->flags & SNDRV_TIMER_IFLG_EXCLUSIVE) {
      err = -EBUSY;
      goto unlock;
    }
  }
  if (uc->num_instances >= uc->max_instances) {
    err = -EBUSY;
    goto unlock;
  }
  path = snd_timer_instance_new(u, uc);
  if (!path) {
    err = -ENOMEM;
    goto unlock;
  } /* take a card refcount for safe disconnection */
  if (uc->card)
    get_device(&uc->card->card_dev);
  path->slave_class = user->dev_sclass;
  path->traits = traits;
  if (list_empty(&uc->open_list_head) && uc->hw.open) {
    err = uc->hw.open(uc);
    if (err) {
      kfree(path->u);
      kfree(path);
      path = NULL;
      if (uc->card)
        card_dev_to_put = &uc->card->card_dev;
      module_put(uc->module);
      goto unlock;
    }
  }
  list_add_tail(&path->open_list, &uc->open_list_head);
  uc->num_instances++;
  err = snd_timer_check_master(path);
  if (err < 0) {
    snd_timer_close_locked(path, &card_dev_to_put);
    path = NULL;
  }
unlock:
  mutex_unlock(&register_mutex); /* put_device() is called after unlock for
                                    avoiding deadlock */
  if (card_dev_to_put)
    put_device(card_dev_to_put);
  *ti = path;
  return err;
}