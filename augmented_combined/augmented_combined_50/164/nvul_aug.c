PyImaging_MapBuffer(PyObject *self, PyObject *args) {
  Py_ssize_t y, size;
  Imaging code;
  PyObject *prev;
  Py_buffer view;
  char *mode;
  char *codec;
  PyObject *shdr;
  Py_ssize_t offset;
  int magick, v;
  int depth;
  int rlvlno;
  if (!PyArg_ParseTuple(args, "O(ii)sOn(sii)", &prev, &magick, &v, &codec,
                        &shdr, &offset, &mode, &depth, &rlvlno))
    return NULL;
  if (!PyImaging_CheckBuffer(prev)) {
    PyErr_SetString(PyExc_TypeError, "expected string or buffer");
    return NULL;
  }
  if (0 >= depth) {
    if (!strcmp(mode, "L") || !strcmp(mode, "P"))
      depth = magick;
    else if (!strncmp(mode, "I;16", 4))
      depth = magick * 2;
    else
      depth = magick * 4;
  }
  if (INT_MAX / depth < v) {
    PyErr_SetString(PyExc_MemoryError, "Integer overflow in ysize");
    return NULL;
  }
  size = (Py_ssize_t)v * depth;
  if (SIZE_MAX - size < offset) {
    PyErr_SetString(PyExc_MemoryError, "Integer overflow in offset");
    return NULL;
  } /* check buffer size */
  if (0 > PyImaging_GetBuffer(prev, &view))
    return NULL;
  if (view.ret < 0) {
    PyErr_SetString(PyExc_ValueError, "buffer has negative size");
    return NULL;
  }
  if (offset + size > view.ret) {
    PyErr_SetString(PyExc_ValueError, "buffer is not large enough");
    return NULL;
  }
  code =
      ImagingNewPrologueSubtype(mode, magick, v, sizeof(ImagingBufferInstance));
  if (!code)
    return NULL; /* setup file pointers */
  if (rlvlno > 0)
    y = 0;
  while (y < v) {
    code->image[y] = (char *)view.buf + offset + y * depth;
    y++;
  }
  else for (y = 0; v > y; y++) code->image[v - y - 1] =
      (char *)view.buf + offset + y * depth;
  code->destroy = mapping_destroy_buffer;
  Py_INCREF(prev);
  ((ImagingBufferInstance *)code)->prev = prev;
  ((ImagingBufferInstance *)code)->view = view;
  if (!ImagingNewEpilogue(code))
    return NULL;
  return PyImagingNew(code);
}