/* By a Whisker!
 * Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
 * https://github.com/mausimus/dos2026
 * MIT License
 */

#include <conio.h>
#include <malloc.h>
#include <stdio.h>
#include <string.h>

#include "COMMON.H"
#include "IO.H"
#include "LZW.H"
#include "UTILS.H"

#define NUM_FILES (sizeof(packed_files) / sizeof(PackedFile))
#define ZBUF_SIZE 32768
#define MAX_CACHED 16

typedef struct {
  const char *filename;
  u8 *data;
  u32 size;
} CachedFile;

typedef struct {
  const char *filename;
  u32 offset;
  u32 size;
} PackedFile;

static FILE *pack_file;

static PackedFile packed_files[] = {
#include "ASSETS.INC"
};

static CachedFile cached_files[MAX_CACHED];
static int num_cached;

static u8 zbuf[ZBUF_SIZE];

void io_cache(const char *file, u32 size) {
  ASSERT(num_cached < MAX_CACHED);
  cached_files[num_cached].filename = file;
  cached_files[num_cached].size = size;
  cached_files[num_cached].data = (u8 *)get_mem(size);
  io_load(file, cached_files[num_cached].data, size);
  num_cached++;
}

u32 io_len(const char *filename) {
  for (int i = 0; i < NUM_FILES; i++) {
    PackedFile *pf = packed_files + i;
    if (strcmp(pf->filename, filename) == 0) {
      return pf->size;
    }
  }
  fatal(filename);
  return 0;
}

u32 io_read(void *buf, u32 size) {
  u32 r = fread(buf, 1, size, pack_file);
  ASSERT(r == size);
  return r;
}

u32 io_load(const char *file, void *buf, u32 size) {
  for (int i = 0; i < num_cached; i++) {
    CachedFile *cf = cached_files + i;
    if (strcmp(cf->filename, file) == 0) {
      ASSERT(size == cf->size);
      memcpy(buf, cf->data, size);
      return size;
    }
  }
  for (int i = 0; i < NUM_FILES; i++) {
    PackedFile *pf = packed_files + i;
    if (strcmp(pf->filename, file) == 0) {
      fseek(pack_file, pf->offset, SEEK_SET);
      if (file[strlen(file) - 1] == 'Z') {
        ASSERT(pf->size < ZBUF_SIZE);
        fread(zbuf, 1, pf->size, pack_file);
        lzw_decrunch(zbuf, buf, size);
      } else if (size > 0) {
        ASSERT(size <= pf->size);
        u32 r = fread(buf, 1, size, pack_file);
        ASSERT(r == size)
      }
      return size;
    }
  }
  fatal(file);
  return 0;
}

void io_init() {
  pack_file = fopen("WHISKER.RVD", "rb");
  if (pack_file == NULL) {
    fatal("Unable to open assets file");
  }
}

void io_end() {
  if (pack_file) {
    fclose(pack_file);
  }
}
