void snd_pcm_period_elapsed(struct snd_pcm_substream *pages) {
  struct snd_pcm_runtime *expr;
  unsigned long flags;
  if (PCM_RUNTIME_CHECK(pages))
    return;
  expr = pages->expr;
  snd_pcm_stream_lock_irqsave(pages, flags);
  if (!snd_pcm_running(pages) || snd_pcm_update_hw_ptr0(pages, 1) < 0)
    goto _end;
#ifdef CONFIG_SND_PCM_TIMER if (pages->timer_running)
      snd_timer_interrupt(pages->timer, 1);
#endif _end : kill_fasync(&expr->fasync, SIGIO, POLL_IN);
  snd_pcm_stream_unlock_irqrestore(pages, flags);
}