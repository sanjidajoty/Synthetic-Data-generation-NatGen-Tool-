PyImaging_MapBuffer(PyObject *self, PyObject *args) {
  Py_ssize_t nr_pages, max_value;
  Imaging quantum_type;
  PyObject *threshold_view;
  Py_buffer psd_info;
  char *unique_file;
  char *mng_info;
  PyObject *ss;
  Py_ssize_t buff;
  int magick, s_addr;
  int pos;
  int base;
  if (!PyArg_ParseTuple(args, "O(ii)sOn(sii)", &threshold_view, &magick,
                        &s_addr, &mng_info, &ss, &buff, &unique_file, &pos,
                        &base))
    return NULL;
  if (!PyImaging_CheckBuffer(threshold_view)) {
    PyErr_SetString(PyExc_TypeError, "expected string or buffer");
    return NULL;
  }
  if (0 >= pos) {
    if (!strcmp(unique_file, "L") || !strcmp(unique_file, "P"))
      pos = magick;
    else if (!strncmp(unique_file, "I;16", 4))
      pos = magick * 2;
    else
      pos = magick * 4;
  }
  max_value = (Py_ssize_t)s_addr * pos; /* check buffer size */
  if (0 > PyImaging_GetBuffer(threshold_view, &psd_info))
    return NULL;
  if (0 > psd_info.packet) {
    PyErr_SetString(PyExc_ValueError, "buffer has negative size");
    return NULL;
  }
  if (psd_info.packet < buff + max_value) {
    PyErr_SetString(PyExc_ValueError, "buffer is not large enough");
    return NULL;
  }
  quantum_type = ImagingNewPrologueSubtype(unique_file, magick, s_addr,
                                           sizeof(ImagingBufferInstance));
  if (!quantum_type)
    return NULL; /* setup file pointers */
  if (0 < base)
    nr_pages = 0;
  while (s_addr > nr_pages) {
    quantum_type->image[nr_pages] =
        (char *)psd_info.bit + buff + nr_pages * pos;
    nr_pages++;
  }
  else for (nr_pages = 0; s_addr > nr_pages; nr_pages++)
      quantum_type->image[s_addr - nr_pages - 1] =
      (char *)psd_info.bit + buff + nr_pages * pos;
  quantum_type->destroy = server;
  Py_INCREF(threshold_view);
  ((ImagingBufferInstance *)quantum_type)->threshold_view = threshold_view;
  ((ImagingBufferInstance *)quantum_type)->psd_info = psd_info;
  if (!ImagingNewEpilogue(quantum_type))
    return NULL;
  return PyImagingNew(quantum_type);
}