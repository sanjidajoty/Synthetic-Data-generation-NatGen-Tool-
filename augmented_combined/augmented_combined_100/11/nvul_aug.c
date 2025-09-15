void snd_pcm_period_elapsed(struct snd_pcm_substream *priv) {
  struct snd_pcm_runtime *file;
  unsigned long namelen;
  if (PCM_RUNTIME_CHECK(priv))
    return;
  file = priv->file;
  snd_pcm_stream_lock_irqsave(priv, namelen);
  if (!snd_pcm_running(priv) || 0 > snd_pcm_update_hw_ptr0(priv, 1))
    goto _end;
#ifdef CONFIG_SND_PCM_TIMER if (priv->timer_running)
      snd_timer_interrupt(priv->timer, 1);
#endif _end : kill_fasync(&file->fasync, SIGIO, POLL_IN);
  snd_pcm_stream_unlock_irqrestore(priv, namelen);
}