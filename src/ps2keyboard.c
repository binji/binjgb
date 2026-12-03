/*
 * Copyright (C) 2026 Nolan Baker
 *
 * This software may be modified and distributed under the terms
 * of the MIT license.  See the LICENSE file for details.
 */

#include "ps2keyboard.h"

static Bool ps2_keyboard_push(Ps2Keyboard* kb, u8 byte) {
  u8 next_tail = (kb->tail + 1) % PS2_KEYBOARD_QUEUE_SIZE;
  if (next_tail == kb->head) {
    return FALSE;
  }
  kb->queue[kb->tail] = byte;
  kb->tail = next_tail;
  return TRUE;
}

Bool ps2_keyboard_queue_scan_code(Ps2Keyboard* kb, PS2ScanCode scan_code) {
  if (!kb->connected) {
    return FALSE;
  }
  /* Each scan code needs two queue slots. */
  u32 used =
      (kb->tail + PS2_KEYBOARD_QUEUE_SIZE - kb->head) % PS2_KEYBOARD_QUEUE_SIZE;
  if (used + 2 > PS2_KEYBOARD_QUEUE_SIZE - 1) {
    return FALSE;
  }

  /* Odd parity: the parity bit makes the total number of 1s odd. */
  u8 ones = 0;
  int i;
  for (i = 0; i < 8; ++i) {
    ones += (scan_code >> i) & 1;
  }
  u8 parity = (ones & 1) ? 0 : 1;

  /* The serial port shifts MSB first, so the 11-bit frame is laid out as:
   *   byte 0: start(0) d0 d1 d2 d3 d4 d5 d6
   *   byte 1: d7 parity stop(1) 0 0 0 0 0 */
  u8 frame0 = 0;
  for (i = 0; i < 7; ++i) {
    frame0 |= ((scan_code >> i) & 1) << (6 - i);
  }
  u8 frame1 = (scan_code & 0x80) | (parity << 6) | (1 << 5);
  ps2_keyboard_push(kb, frame0);
  ps2_keyboard_push(kb, frame1);
  return TRUE;
}

Bool ps2_keyboard_pop_serial_byte(Ps2Keyboard* kb, u8* out_byte) {
  if (kb->head == kb->tail) {
    return FALSE;
  }
  *out_byte = kb->queue[kb->head];
  kb->head = (kb->head + 1) % PS2_KEYBOARD_QUEUE_SIZE;
  return TRUE;
}

void ps2_keyboard_clear(Ps2Keyboard* kb) {
  kb->head = kb->tail = 0;
}
