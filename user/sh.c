#include "ulib.h"

static void readline(char *buf, int max) {
  int n = 0;
  for (;;) {
    char c = getchar();
    if (c == '\r' || c == '\n') break;
    if (c == 8 || c == 127) {                 // backspace
      if (n > 0) { n--; print("\b \b"); }
    } else if (c >= ' ' && n < max - 1) {
      char echo[2] = {c, 0};
      print(echo);
      buf[n++] = c;
    }
  }
  buf[n] = 0;
  print("\n");
}

int main(void) {
  char line[16];
  print("toyos shell. Type help.\n");
  for (;;) {
    print("$ ");
    readline(line, sizeof(line));
    if (!line[0]) continue;
    if (line[0] == 'h' && line[1] == 'e' && line[2] == 'l' && line[3] == 'p' && !line[4]) {
      print("programs: hello forktest spy\n");
      continue;
    }
    int pid = fork();
    if (pid == 0) {
      exec(line);
      print("not found\n");
      exit();
    }
    if (pid < 0) print("fork failed\n");
    else wait();
  }
}
