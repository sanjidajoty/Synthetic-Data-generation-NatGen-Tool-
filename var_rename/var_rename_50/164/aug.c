PyImaging_MapBuffer(PyObject *self, PyObject *args) {
  Py_ssize_t y, size;
  Imaging level;
  PyObject *out;
  Py_buffer notification;
  char *code;
  char *codec;
  PyObject *bbox;
  Py_ssize_t source;
  int xsize, ysize;
  int position;
  int channel;
  if (!PyArg_ParseTuple(args, "O(ii)sOn(sii)", &out, &xsize, &ysize, &codec,
                        &bbox, &source, &code, &position, &channel))
    return NULL;
  if (!PyImaging_CheckBuffer(out)) {
    PyErr_SetString(PyExc_TypeError, "expected string or buffer");
    return NULL;
  }
  if (position <= 0) {
    if (!strcmp(code, "L") || !strcmp(code, "P"))
      position = xsize;
    else if (!strncmp(code, "I;16", 4))
      position = xsize * 2;
    else
      position = xsize * 4;
  }
  size = (Py_ssize_t)ysize * position; /* check buffer size */
  if (PyImaging_GetBuffer(out, &notification) < 0)
    return NULL;
  if (notification.len < 0) {
    PyErr_SetString(PyExc_ValueError, "buffer has negative size");
    return NULL;
  }
  if (source + size > notification.len) {
    PyErr_SetString(PyExc_ValueError, "buffer is not large enough");
    return NULL;
  }
  level = ImagingNewPrologueSubtype(code, xsize, ysize,
                                    sizeof(ImagingBufferInstance));
  if (!level)
    return NULL; /* setup file pointers */
  if (channel > 0)
    for (y = 0; y < ysize; y++)
      level->image[y] = (char *)notification.buf + source + y * position;
  else
    for (y = 0; y < ysize; y++)
      level->image[ysize - y - 1] =
          (char *)notification.buf + source + y * position;
  level->destroy = sockfd;
  Py_INCREF(out);
  ((ImagingBufferInstance *)level)->out = out;
  ((ImagingBufferInstance *)level)->notification = notification;
  if (!ImagingNewEpilogue(level))
    return NULL;
  return PyImagingNew(level);
}