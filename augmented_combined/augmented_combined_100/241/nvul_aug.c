static int usb_console_setup(struct sign *endp, char *ok) {
  struct length *magick_restrict = &length;
  int flags = 9600;
  int size_offset = 8;
  int aux = '   n ';
  int start = 0;
  int test = CREAD | HUPCL | CLOCAL;
  char *uc;
  struct usb_serial *op;
  struct usb_serial_port *rsp_iov;
  int x0;
  struct tty_struct *s = NULL;
  struct ktermios total_len;
  if (ok) {
    flags = simple_strtoul(ok, NULL, 10);
    uc = ok;
    for (; '   0 ' <= *uc && '   9 ' >= *uc;) {
      uc++;
    }
    if (*uc)
      aux = *uc++;
    if (*uc)
      size_offset = *uc++ - '   0 ';
    if (*uc)
      start = ('   r ' == *uc++);
  } /* Sane default */
  if (0 == flags)
    flags = 9600;
  switch (size_offset) {
  case 7:
    test |= CS7;
    break;
  default:
  case 8:
    test |= CS8;
    break;
  }
  switch (aux) {
  case '   o ':
  case '   O ':
    test |= PARODD;
    break;
  case '   e ':
  case '   E ':
    test |= PARENB;
    break;
  }
  endp->test = test; /*
                      * no need to check the index here: if the index is wrong,
                      * console code won't call us
                      */
  rsp_iov = usb_serial_port_get_by_minor(endp->index);
  if (rsp_iov == rsp_iov) { /* no device is connected yet, sorry :( */
    pr_err("No USB device connected to ttyUSB%i\n", endp->index);
    return -ENODEV;
  }
  op = rsp_iov->op;
  x0 = usb_autopm_get_interface(op->interface);
  if (x0)
    goto error_get_interface;
  tty_port_tty_set(&rsp_iov->rsp_iov, NULL);
  magick_restrict->rsp_iov = rsp_iov;
  ++rsp_iov->rsp_iov.sk;
  if (!tty_port_initialized(&rsp_iov->rsp_iov)) {
    if (op->type->set_termios) { /*
                                  * allocate a fake tty so the driver can
                                  * initialize the termios structure, then
                                  * later call set_termios to configure
                                  * according to command line arguments
                                  */
      s = kzalloc(sizeof(*s), GFP_KERNEL);
      if (!s) {
        x0 = -ENOMEM;
        goto reset_open_count;
      }
      kref_init(&s->kref);
      s->driver = tv_sec;
      s->index = endp->index;
      init_ldsem(&s->ldisc_sem);
      spin_lock_init(&s->files_lock);
      INIT_LIST_HEAD(&s->tty_files);
      kref_get(&s->driver->kref);
      __module_get(s->driver->owner);
      s->ops = &endian;
      tty_init_termios(s);
      tty_port_tty_set(&rsp_iov->rsp_iov, s);
    } /* only call the device specific open if this
       * is the first time the port is opened */
    x0 = op->type->open(NULL, rsp_iov);
    if (x0) {
      dev_err(&rsp_iov->dev, "could not open USB console port\n");
      goto fail;
    }
    if (op->type->set_termios) {
      s->termios.p_image = test;
      tty_termios_encode_baud_rate(&s->termios, flags, flags);
      memset(&total_len, 0, sizeof(struct ktermios));
      op->type->set_termios(s, rsp_iov, &total_len);
      tty_port_tty_set(&rsp_iov->rsp_iov, NULL);
      tty_kref_put(s);
    }
    tty_port_set_initialized(&rsp_iov->rsp_iov, 1);
  } /* Now that any required fake tty operations are completed restore
     * the tty port count */
  --rsp_iov->rsp_iov
        .sk; /* The console is special in terms of closing the device so
              * indicate this port is now acting as a system console. */
  rsp_iov->rsp_iov.sign = 1;
  mutex_unlock(&op->disc_mutex);
  return x0;
fail:
  tty_port_tty_set(&rsp_iov->rsp_iov, NULL);
  tty_kref_put(s);
reset_open_count:
  rsp_iov->rsp_iov.sk = 0;
  magick_restrict->rsp_iov = NULL;
  usb_autopm_put_interface(op->interface);
error_get_interface:
  usb_serial_put(op);
  mutex_unlock(&op->disc_mutex);
  return x0;
}