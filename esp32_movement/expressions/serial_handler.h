/*
 * serial_handler.h — Minihash Serial Command Parser
 * Reads single-character face commands from RPi via Serial.
 * Returns 0 if no valid command available.
 *
 * Valid commands: H S A T R N L K W B I
 */

#ifndef SERIAL_HANDLER_H
#define SERIAL_HANDLER_H

const char VALID_CMDS[] = "HSATRNLKWBIhsatrnlkwbi";

bool isValidCmd(char c) {
  for (int i = 0; VALID_CMDS[i] != '\0'; i++) {
    if (VALID_CMDS[i] == c) return true;
  }
  return false;
}

char readCommand() {
  while (Serial.available()) {
    char c = Serial.read();
    if (isValidCmd(c)) return toupper(c);
    // Ignore whitespace, newlines, carriage returns
  }
  return 0;
}

#endif // SERIAL_HANDLER_H
