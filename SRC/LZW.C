/* By a Whisker!
 * Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
 * https://github.com/mausimus/dos2026
 * MIT License
 */

#include "LZW.H"

#define RESET_CODE 256
#define END_CODE 257
#define START_WIDTH 8

#define DICT_SIZE 4096
#define DICT_DATA 65536

u32 max_data_len = 0;

// LZW dictionary
static u16 size;
static u8 len[DICT_SIZE];
static u16 ofs[DICT_SIZE];
static u8 data[DICT_DATA];

static u16 *iptr;      // input data pointer
static u16 iv;         // last read value
static u16 bits_left;  // bits left in v
static u8 *optr;       // output data pointer

// read bits from input
static u16 read_bits(u16 count) {
  u16 rv = 0;
  if (count < bits_left) {
    rv = iv;
    rv &= (1 << count) - 1;
    iv >>= count;
    bits_left -= count;
    return rv;
  } else if (count == bits_left) {
    rv = iv;
    iptr++;
    iv = *iptr;
    bits_left = 16;
    return rv;
  } else {
    u16 read = bits_left;
    u16 left = count - bits_left;
    rv = iv;
    iptr++;
    iv = *iptr;
    bits_left = 16 - left;
    //    ASSERT(left < bits_left)
    u16 v2 = iv;
    v2 &= (1 << left) - 1;
    iv >>= left;
    //    bits_left -= left;
    return (v2 << read) + rv;
  }
}

// initialize dictionary with all single bytes
static void dict_init() {
  size = END_CODE + 1;
  for (int i = 0; i <= END_CODE; i++) {
    len[i] = 1;
    ofs[i] = i;
    data[i] = i;
  }
  len[size] = 0;
  ofs[size] = END_CODE + 1;
}

// add to next symbol
static void dict_append(u8 v) {
  int data_ofs = (int)ofs[size] + (int)len[size];
  ASSERT(data_ofs < DICT_DATA)
  data[data_ofs] = v;
  len[size]++;
}

// commit current symbol
static void dict_commit() {
  size++;
  ASSERT(size < DICT_SIZE)
  len[size] = 0;
  ofs[size] = ofs[size - 1] + len[size - 1];
}

// output dictionary symbol
static void dict_out(int symbol) {
  u8 *start = data + ofs[symbol];
  u8 slen = len[symbol];
  for (int i = 0; i < slen; i++) {
    *optr++ = *start++;
  }
}

// duplicate dictionary symbol
static void dict_copy(int symbol) {
  u8 slen = len[symbol];
  u8 *src = data + ofs[symbol];
  u8 *dst = data + ofs[size];
  for (int i = 0; i < slen; i++) {
    //    ASSERT(data_ofs < DICT_DATA)
    *dst++ = *src++;
  }
  len[size] = slen;
}

static void lzw_init(u8 *input, u8 *output) {
  iptr = (u16 *)input;
  iv = *iptr;
  bits_left = 16;
  optr = output;
  dict_init();
}

static void check_max() {
  u32 curr_len = ofs[size] + len[size];
  if (curr_len > max_data_len)
    max_data_len = curr_len;
}

static u32 delzw() {
  u8 cur_size = START_WIDTH;
  u8 *out_start = optr;
  while (true) {
    u16 code = read_bits(cur_size + 1);
    if (code == RESET_CODE) {
      check_max();
      dict_init();
      cur_size = START_WIDTH;
      continue;
    } else if (code == END_CODE) {
      break;
    }
    dict_out(code);
    u8 first_char = data[ofs[code]];
    if (code == size) {
      *optr++ = first_char;
    }
    if (len[size] > 0) {
      dict_append(first_char);
      dict_commit();
      u16 next_size = size + 1;
      if ((next_size & (next_size - 1)) == 0 && next_size != DICT_SIZE) {
        // width increase
        cur_size++;
      }
    }
    // move output / preserve
    dict_copy(code);
  }
  check_max();
  return optr - out_start;
}

void lzw_decrunch(u8 *in_buf, u8 *out_buf, u32 out_size) {
  lzw_init(in_buf, out_buf);
  u32 len = delzw();
  ASSERT(out_size == len)
}
