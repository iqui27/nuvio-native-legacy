#include <assert.h>
#include <string.h>
#include <stdio.h>

static int clamp_percent(int value) {
  return value < 0 ? 0 : value > 100 ? 100 : value;
}

static int header_line(const char *line, char *name, size_t name_size,
                       char *value, size_t value_size) {
  const char *colon = line ? strchr(line, ':') : NULL;
  size_t n;
  if (!colon || colon == line) return 0;
  n = (size_t)(colon - line);
  while (n && line[n - 1] == ' ') n--;
  if (!n || n >= name_size) return 0;
  memcpy(name, line, n);
  name[n] = 0;
  while (*++colon == ' ') {}
  if (strlen(colon) >= value_size) return 0;
  strcpy(value, colon);
  return 1;
}

int main(void) {
  char name[32], value[64];
  assert(clamp_percent(-1) == 0);
  assert(clamp_percent(101) == 100);
  assert(clamp_percent(50) == 50);
  assert(header_line("Referer: https://example.test", name, sizeof name,
                     value, sizeof value));
  assert(!strcmp(name, "Referer"));
  assert(!strcmp(value, "https://example.test"));
  assert(!header_line("missing separator", name, sizeof name, value, sizeof value));
  puts("video_apple_contract: ok");
  return 0;
}
