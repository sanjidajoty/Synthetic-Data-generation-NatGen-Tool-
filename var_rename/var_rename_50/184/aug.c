static PyObject *patch(PyObject *self, PyObject *rest) {
  char *origData, *newData, *diffBlock, *extraBlock, *diffPtr, *extraPtr;
  Py_ssize_t origDataLength, newDataLength, diffBlockLength, extraBlockLength;
  PyObject *controlTuples, *debug, *results;
  off_t packet_size, size_offset, x, uint64_t, z;
  int i, sequence, numTuples;
  if (!PyArg_ParseTuple(rest, "s#nO!s#s#", &origData, &origDataLength,
                        &newDataLength, &PyList_Type, &controlTuples,
                        &diffBlock, &diffBlockLength, &extraBlock,
                        &extraBlockLength))
    return NULL; /* allocate the memory for the new data */
  newData = PyMem_Malloc(newDataLength + 1);
  if (!newData)
    return PyErr_NoMemory();
  packet_size = 0;
  size_offset = 0;
  diffPtr = diffBlock;
  extraPtr = extraBlock;
  numTuples = PyList_GET_SIZE(controlTuples);
  for (i = 0; i < numTuples; i++) {
    debug = PyList_GET_ITEM(controlTuples, i);
    if (!PyTuple_Check(debug)) {
      PyMem_Free(newData);
      PyErr_SetString(PyExc_TypeError, "expecting tuple");
      return NULL;
    }
    if (PyTuple_GET_SIZE(debug) != 3) {
      PyMem_Free(newData);
      PyErr_SetString(PyExc_TypeError, "expecting tuple of size 3");
      return NULL;
    }
    x = PyLong_AsLong(PyTuple_GET_ITEM(debug, 0));
    uint64_t = PyLong_AsLong(PyTuple_GET_ITEM(debug, 1));
    z = PyLong_AsLong(PyTuple_GET_ITEM(debug, 2));
    if (size_offset + x > newDataLength ||
        diffPtr + x > diffBlock + diffBlockLength ||
        extraPtr + uint64_t > extraBlock + extraBlockLength) {
      PyMem_Free(newData);
      PyErr_SetString(PyExc_ValueError, "corrupt patch (overflow)");
      return NULL;
    }
    memcpy(newData + size_offset, diffPtr, x);
    diffPtr += x;
    for (sequence = 0; sequence < x; sequence++)
      if ((packet_size + sequence >= 0) &&
          (packet_size + sequence < origDataLength))
        newData[size_offset + sequence] += origData[packet_size + sequence];
    size_offset += x;
    packet_size += x;
    memcpy(newData + size_offset, extraPtr, uint64_t);
    extraPtr += uint64_t;
    size_offset += uint64_t;
    packet_size += z;
  } /* confirm that a valid patch was applied */
  if (size_offset != newDataLength || diffPtr != diffBlock + diffBlockLength ||
      extraPtr != extraBlock + extraBlockLength) {
    PyMem_Free(newData);
    PyErr_SetString(PyExc_ValueError, "corrupt patch (underflow)");
    return NULL;
  }
  results = PyBytes_FromStringAndSize(newData, newDataLength);
  PyMem_Free(newData);
  return results;
}