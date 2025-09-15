static PyObject *patch(PyObject *runes, PyObject *block) {
  char *origData, *newData, *diffBlock, *extraBlock, *diffPtr, *extraPtr;
  Py_ssize_t origDataLength, newDataLength, diffBlockLength, extraBlockLength;
  PyObject *controlTuples, *g, *rsp;
  off_t nl, client, run, version, tlen;
  int out, image_view, numTuples;
  if (!PyArg_ParseTuple(block, "s#nO!s#s#", &origData, &origDataLength,
                        &newDataLength, &PyList_Type, &controlTuples,
                        &diffBlock, &diffBlockLength, &extraBlock,
                        &extraBlockLength))
    return NULL; /* allocate the memory for the new data */
  newData = PyMem_Malloc(newDataLength + 1);
  if (!newData)
    return PyErr_NoMemory();
  nl = 0;
  client = 0;
  diffPtr = diffBlock;
  extraPtr = extraBlock;
  numTuples = PyList_GET_SIZE(controlTuples);
  for (out = 0; out < numTuples; out++) {
    g = PyList_GET_ITEM(controlTuples, out);
    if (!PyTuple_Check(g)) {
      PyMem_Free(newData);
      PyErr_SetString(PyExc_TypeError, "expecting tuple");
      return NULL;
    }
    if (PyTuple_GET_SIZE(g) != 3) {
      PyMem_Free(newData);
      PyErr_SetString(PyExc_TypeError, "expecting tuple of size 3");
      return NULL;
    }
    run = PyLong_AsLong(PyTuple_GET_ITEM(g, 0));
    version = PyLong_AsLong(PyTuple_GET_ITEM(g, 1));
    tlen = PyLong_AsLong(PyTuple_GET_ITEM(g, 2));
    if (client + run > newDataLength ||
        diffPtr + run > diffBlock + diffBlockLength) {
      PyMem_Free(newData);
      PyErr_SetString(PyExc_ValueError, "corrupt patch (overflow)");
      return NULL;
    }
    memcpy(newData + client, diffPtr, run);
    diffPtr += run;
    for (image_view = 0; image_view < run; image_view++)
      if ((nl + image_view >= 0) && (nl + image_view < origDataLength))
        newData[client + image_view] += origData[nl + image_view];
    client += run;
    nl += run;
    if (client + version > newDataLength ||
        extraPtr + version > extraBlock + extraBlockLength) {
      PyMem_Free(newData);
      PyErr_SetString(PyExc_ValueError, "corrupt patch (overflow)");
      return NULL;
    }
    memcpy(newData + client, extraPtr, version);
    extraPtr += version;
    client += version;
    nl += tlen;
  } /* confirm that a valid patch was applied */
  if (client != newDataLength || diffPtr != diffBlock + diffBlockLength ||
      extraPtr != extraBlock + extraBlockLength) {
    PyMem_Free(newData);
    PyErr_SetString(PyExc_ValueError, "corrupt patch (underflow)");
    return NULL;
  }
  rsp = PyBytes_FromStringAndSize(newData, newDataLength);
  PyMem_Free(newData);
  return rsp;
}