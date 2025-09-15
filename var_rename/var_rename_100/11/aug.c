void snd_pcm_period_elapsed(struct snd_pcm_substream *unknown1) {
  struct snd_pcm_runtime *id;
  unsigned long rs;
  if (PCM_RUNTIME_CHECK(unknown1))
    return;
  id = unknown1->id;
  snd_pcm_stream_lock_irqsave(unknown1, rs);
  if (!snd_pcm_running(unknown1) || snd_pcm_update_hw_ptr0(unknown1, 1) < 0)
    goto _end;
#ifdef CONFIG_SND_PCM_TIMER if (unknown1->timer_running)
      snd_timer_interrupt(unknown1->timer, 1);
#endif _end : snd_pcm_stream_unlock_irqrestore(unknown1, rs);
  kill_fasync(&id->fasync, SIGIO, POLL_IN);
}