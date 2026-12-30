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

// If line starts with the word cmd, return what follows it, else 0.
static char *arg(char *line, const char *cmd) {
  while (*cmd) if (*line++ != *cmd++) return 0;
  if (*line == ' ') return line + 1;
  return *line ? 0 : line;
}

// Returns 1 if the line was a file command.
static int file_command(char *line) {
  static char data[512];
  char *a;
  if (arg(line, "ls")) {
    syscall(11, 0, 0);
  } else if ((a = arg(line, "cat"))) {
    long n = syscall3(9, (long)a, (long)data, sizeof(data) - 1);
    if (n < 0) print("no such file\n");
    else { data[n] = 0; print(data); print("\n"); }
  } else if ((a = arg(line, "rm"))) {
    if (syscall(10, (long)a, 0) < 0) print("no such file\n");
  } else if ((a = arg(line, "write"))) {      // write NAME TEXT
    char *text = a;
    while (*text && *text != ' ') text++;
    if (*text) *text++ = 0;
    long n = 0;
    while (text[n]) n++;
    if (syscall3(8, (long)a, (long)text, n) < 0) print("write failed\n");
  } else {
    return 0;
  }
  return 1;
}

int main(void) {
  char line[64];
  print("toyos shell. Type help.\n");
  for (;;) {
    print("$ ");
    readline(line, sizeof(line));
    if (!line[0]) continue;
    if (line[0] == 'h' && line[1] == 'e' && line[2] == 'l' && line[3] == 'p' && !line[4]) {
      print("programs: hello forktest spy cowtest\nfiles: ls, cat NAME, rm NAME, write NAME TEXT\n");
      continue;
    }
    if (file_command(line)) continue;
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
