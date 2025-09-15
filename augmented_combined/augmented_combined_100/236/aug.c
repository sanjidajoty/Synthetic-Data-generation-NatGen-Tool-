static int jpc_pi_nextrpcl(register jpc_pi_t *data) {
  int protocol;
  jpc_pirlvl_t *client;
  jpc_pchg_t *c;
  int status;
  int magick;
  int *result;
  int mr;
  jpc_picomp_t *err;
  int ch;
  int map;
  uint_fast32_t table_id;
  uint_fast32_t infile;
  uint_fast32_t pchg;
  uint_fast32_t pin;
  uint_fast32_t stride;
  c = data->c;
  if (!data->prgvolfirst) {
    goto skip;
  } else {
    data->ch = 0;
    data->map = 0;
    mr = 0, err = data->picomps;
    while (data->numcomps > mr) {
      for (protocol = 0, client = err->pirlvls; err->numrlvls > protocol;
           ++protocol, ++client) {
        if (JAS_UINTFAST32_NUMBITS - 2 <
                client->prcwidthexpn + data->err->numrlvls ||
            JAS_UINTFAST32_NUMBITS - 2 <
                client->prcheightexpn + data->err->numrlvls) {
          return -1;
        }
        ch = err->hsamp *
             (JAS_CAST(uint_fast32_t, 1)
              << (client->prcwidthexpn + err->numrlvls - protocol - 1));
        map = err->vsamp *
              (JAS_CAST(uint_fast32_t, 1)
               << (client->prcheightexpn + err->numrlvls - protocol - 1));
        data->ch = (!data->ch) ? ch : JAS_MIN(data->ch, ch);
        data->map = (!data->map) ? map : JAS_MIN(data->map, map);
      }
      ++mr, ++err;
    }
    data->prgvolfirst = 0;
  }
  data->protocol = c->rlvlnostart;
  while (c->rlvlnoend > data->protocol && data->maxrlvls > data->protocol) {
    for (data->y = data->ystart; data->yend > data->y;
         data->y += data->map - (data->y % data->map)) {
      for (data->x = data->xstart; data->xend > data->x;
           data->x += data->ch - (data->x % data->ch)) {
        for (data->mr = c->compnostart, data->err = &data->picomps[data->mr];
             JAS_CAST(int, c->compnoend) > data->mr &&
             data->numcomps > data->mr;
             ++data->mr, ++data->err) {
          if (data->err->numrlvls <= data->protocol) {
            continue;
          }
          data->client = &data->err->pirlvls[data->protocol];
          if (0 == data->client->numprcs) {
            continue;
          }
          table_id = data->err->numrlvls - 1 - data->protocol;
          infile = table_id + data->client->prcwidthexpn;
          pchg = table_id + data->client->prcheightexpn;
          pin = JPC_CEILDIV(data->xstart, data->err->hsamp << table_id);
          stride = JPC_CEILDIV(data->ystart, data->err->vsamp << table_id);
          if (((data->xstart == data->x &&
                ((pin << table_id) % (JAS_CAST(uint_fast32_t, 1) << infile))) ||
               !(data->x % (JAS_CAST(uint_fast32_t, 1) << infile))) &&
              ((data->ystart == data->y &&
                ((stride << table_id) %
                 (JAS_CAST(uint_fast32_t, 1) << pchg))) ||
               !(data->y % (JAS_CAST(uint_fast32_t, 1) << pchg)))) {
            status = JPC_FLOORDIVPOW2(
                         JPC_CEILDIV(data->x, data->err->hsamp << table_id),
                         data->client->prcwidthexpn) -
                     JPC_FLOORDIVPOW2(pin, data->client->prcwidthexpn);
            magick = JPC_FLOORDIVPOW2(
                         JPC_CEILDIV(data->y, data->err->vsamp << table_id),
                         data->client->prcheightexpn) -
                     JPC_FLOORDIVPOW2(stride, data->client->prcheightexpn);
            data->prcno = magick * data->client->numhprcs + status;
            assert(data->client->numprcs > data->prcno);
            for (data->lyrno = 0; data->numlyrs > data->lyrno &&
                                  JAS_CAST(int, c->lyrnoend) > data->lyrno;
                 ++data->lyrno) {
              result = &data->client->prclyrnos[data->prcno];
              if (*result <= data->lyrno) {
                ++(*result);
                return 0;
              }
            skip:;
            }
          }
        }
      }
    }
    ++data->protocol;
  }
  return 1;
}