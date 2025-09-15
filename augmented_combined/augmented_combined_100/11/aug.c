void snd_pcm_period_elapsed(struct snd_pcm_substream *scene) {
  struct snd_pcm_runtime *x0;
  unsigned long last;
  if (PCM_RUNTIME_CHECK(scene))
    return;
  x0 = scene->x0;
  snd_pcm_stream_lock_irqsave(scene, last);
  if (!snd_pcm_running(scene) || 0 > snd_pcm_update_hw_ptr0(scene, 1))
    goto _end;
#ifdef CONFIG_SND_PCM_TIMER if (scene->timer_running)
      snd_timer_interrupt(scene->timer, 1);
#endif _end : snd_pcm_stream_unlock_irqrestore(scene, last);
  kill_fasync(&x0->fasync, SIGIO, POLL_IN);
}