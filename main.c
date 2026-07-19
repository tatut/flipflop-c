#include "aoc.h"
#include "stb_ds.h"
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>

str slurp(int p) {
  char filename[16];
  snprintf(filename, 16, "puzzle%d.txt", p);
  FILE *f = fopen(filename, "r");
  if (!f) goto fail;
  struct stat fs;
  int in = fileno(f);
  if (fstat(in, &fs) == -1)
    goto fail;
  char *map = mmap(0, fs.st_size, PROT_READ, MAP_SHARED, in, 0);
  if (!map)
    goto fail;
  char *data = malloc(fs.st_size);
  memcpy(data, map, fs.st_size);
  munmap(map, fs.st_size);
  return (str){.data = data, .len = fs.st_size};
fail:
  fprintf(stderr, "Failed to slurp: %s\n", filename);
  exit(1);
}

/* Coffee cup heating/cooling */
void puzzle1(str input) {
  str *lines = str_lines(input);
  ssize_t num_lines = arrlen(lines);
  long reheat = 0, reheat_or_cool = 0, preferred = 0;
  for (int i = 0; i < num_lines; i++) {
    long temp = str_to_long(lines[i]);
    if (temp < 60) {
      reheat += (60 - temp);
      reheat_or_cool += (60 - temp);
    } else if (temp > 60) {
      reheat_or_cool += (temp-60)*5;
    }
    if (i < (num_lines / 2)) {
      long pref = str_to_long(lines[(num_lines / 2) + i]);
      if (temp < pref)
        preferred += (pref - temp);
      else if (temp > pref)
        preferred += (temp - pref) * 5;
    }

  }
  printf("Part1: %ld\nPart2: %ld\nPart3: %ld\n", reheat, reheat_or_cool, preferred);
}

/* Laser cleaning robot */
static inline void move_robot(int *i, char ins) {
  if (ins == '<') {
    *i = *i - 1;
    if (*i < 0)
      *i = 99;
  } else if (ins == '>') {
    *i = (*i + 1) % 100;
  }
}

void puzzle2(str orig_in) {
  //  orig_in = str_constant("><>><<>><<<>>>>><><><><><>>>>>");
  str in = str_trim(orig_in);
  int temp[100] = {0};
  int s = 0;
  int max_temp=0;
  while (in.len) {
    move_robot(&s, in.data[0]);
    temp[s]++;
    if (temp[s] > max_temp) {
      max_temp = temp[s];
    }
    in = str_drop(in,1);
  }
  for (int i = 0; i < 100; i++) {
    if (temp[i] == max_temp) {
      printf("Part1: %d\n", temp[i] * (i + 1));
      break;
    }
  }

  // part2, 1st segment moves with reverse directions
  in = str_trim(orig_in);
  s = 0;
  int w = 0; // moving wall segment
  int hits = 0;
  for (int i = 0; i < in.len; i++) {
    int idx;
    move_robot(&s, in.data[i]);
    move_robot(&w, in.data[in.len - 1 - i]);
    if(s == w) hits++;
  }
  printf("Part2: %d\n", hits);

  // part3, all segments move
  bzero(temp, sizeof(int) * 100);
  int delta = 0; // how many places segments have moved
  s = 0;
  max_temp = 0;
  for (int i = 0; i < in.len; i++) {
    move_robot(&s, in.data[i]);
    int ins = in.data[in.len - 1 - i];
    delta = delta + (ins == '<' ? 1 : -1);
    int idx = (s + delta) % 100;
    if(idx < 0) idx = 100+idx;
    temp[idx]++;
    if (temp[idx] > max_temp) {
      max_temp = temp[idx];
    }
  }
  for (int i = 0; i < 100; i++) {
    if (temp[i] == max_temp) {
      printf("Part3: %d\n", temp[i] * (i + 1));
      break;
    }
  }
}

int pw_strength(str pw, int part) {
    int has_lower = 0, has_upper = 0, has_digit = 0, has_seven = 0,
        has_non_seven = 0;
    int repeat = 0;
    int repeat_len = 0;
    int max_repeat = 0;
    int mul = 1;
    if (part > 1 && (str_find(pw, str_constant("red")) != -1 ||
                     str_find(pw, str_constant("green")) != -1 ||
                     str_find(pw, str_constant("blue")) != -1))
      mul = 3;
    for (int i = 0; i < pw.len; i++) {
      int c = pw.data[i];
      has_lower |= (c >= 'a' && c <= 'z');
      has_upper |= (c >= 'A' && c <= 'Z');
      has_digit |= (c >= '0' && c <= '9');
      if(part > 1) {
        has_seven |= (c == '7');
        has_non_seven |= (c != '7' && c >= '0' && c <= '9');
        if (c == repeat) {
          repeat_len++;
        } else {
          if (repeat_len > max_repeat) {
            max_repeat = repeat_len;
          }
          repeat = c;
          repeat_len = 0;
        }
      }
    }
    if (repeat_len > max_repeat) {
      max_repeat = repeat_len;
    }
    if(part == 1)
      return (has_lower + has_upper + has_digit) * pw.len;
    else {
      return (mul * (has_lower + has_upper + has_digit +
                      ((has_seven && !has_non_seven) ? 7 : 0) +
                      ((max_repeat >= 2) ? (max_repeat + 1) * (max_repeat + 1) : 0))) *
             pw.len;
    }
}

void puzzle3(str lines) {
  //lines = str_constant("aaaaa111\nKs3SDblu\neowcdredkcasdblu\nde333333\n7dedlblu\no3klll\n8ebluered\nDkoGreenD7\ngreen037");
  str orig_lines = lines;
  str line;
  int best_p1 = 0;
  str best_p1_pw;
  int best_p2 = 0;
  str best_p2_pw;
  while (str_each_line(&lines, &line)) {
    int strength1 = pw_strength(line, 1);
    if (strength1 > best_p1) {
      best_p1 = strength1;
      best_p1_pw = line;
    }
    int strength2 = pw_strength(line, 2);
    if (strength2 > best_p2) {
      best_p2 = strength2;
      best_p2_pw = line;
    }
  }
  printf("Part1: %.*s\n", (int)best_p1_pw.len, best_p1_pw.data);
  printf("Part2: %.*s\n", (int)best_p2_pw.len, best_p2_pw.data);

  // part3, append single same character to all passwords, get max total score
  char tmp[64];
  long max_score = 0;
  for (int add = 48; add <= 122; add++) {
    if (!((add >= '0' && add <= '9') || (add >= 'a' && add <= 'z') ||
          (add >= 'A' && add <= 'Z')))
      continue;
    lines = orig_lines;
    long score = 0;
    while (str_each_line(&lines, &line)) {
      memcpy(tmp, line.data, line.len);
      tmp[line.len] = add;
      int s = pw_strength((str){.data = tmp, .len = line.len + 1}, 3);
      score += s;
    }
    if (score > max_score) {
      max_score = score;
    }
  }
  printf("Part3: %ld\n", max_score);
}

/* Puzzle 4: Magic Flowerstalk, stem is u8, 0=no leaf, 1=left, 2=right */
int leaf_dir(str in) {
  int idx = str_indexof(in, 'o');
  if (idx == -1)
    return 0;
  if (idx == 0)
    return 1;
  return 2;
}

void puzzle4(str input) {
  str *lines = str_lines(input);
  int leaves = 0;
  // skipping top flower and ground base, cut above 400
  for (int i = 3; i < arrlen(lines) - 401; i++) {
    if(str_indexof(lines[i], 'o') != -1) leaves++;
  }
  printf("Part1: %d\n", leaves);

  // how many times need to swap sides, not including first
  int swaps = 0;
  // go to first leaf
  int at = arrlen(lines) - 1;
  int dir;
  while ((dir = leaf_dir(lines[at])) == 0) at--;
  while (--at) {
    int dir_at = leaf_dir(lines[at]);
    if (dir_at && dir_at != dir) {
      dir = dir_at;
      swaps++;
    }
  }
  printf("Part2: %d\n", swaps);

  // when switching sides (and the last one), the previous snaps off,
  // how many rounds until there are no leaves
  int *dirs = NULL; // dynamic array
  int last_dir = 0;
  for (int i = 3; i < arrlen(lines) - 1; i++) {
    int d = leaf_dir(lines[i]);
    if(d) arrput(dirs, d);
  }

  int rounds = 0;
  while (arrlen(dirs)) {
    for (int i = arrlen(dirs) - 2; i > 0; i--) {
      if (dirs[i] != dirs[i + 1]) {
        arrdel(dirs, i+1);
      }
    }
    arrdel(dirs, 0);
    rounds++;
  }
  printf("Part3: %d\n", rounds-1);
}

/* Puzzle 5: one way city navigation */

#define SZ 50
#define IDX(n) ((n).y * SZ + (n).x)

typedef struct pos2d {
  int x, y;
} pos2d;

char *dirs = "^>v<";

void next_pos(int *x, int *y, char dir) {
  switch (dir) {
  case '^':
    *y = *y - 1;;
    break;
  case 'v':
    *y = *y + 1;
    break;
  case '<':
    *x = *x - 1;
    break;
  case '>':
    *x = *x + 1;
    break;
  }
}
char right_turn(char dir) {
  char r;
  switch (dir) {
  case '^':
    r = '>';
    break;
  case '>':
    r = 'v';
    break;
  case 'v':
    r = '<';
    break;
  case '<':
    r = '^';
    break;
  }
  return r;
}

long distinct_visit_count(int sx, int sy, char *grid) {
  u8 visited[SZ * SZ] = {0};
  queue q = initq(pos2d);
  pos2d n = {.x=sx,.y=sy};
  enq(q, n);

  while (q.size) {
    n = deq(q, pos2d);
    visited[IDX(n)] += 1;
    pos2d n1 = n;
    next_pos(&n1.x, &n1.y, grid[IDX(n)]);
    //printf("(%d,%d) %c (%d,%d)\n", n.x,n.y, grid[IDX(n)], n1.x,n1.y);
    if (!visited[IDX(n1)]) {
      enq(q, n1);
    }
  }
  freeq(&q);
  long vcount=0;
  for (int i = 0; i < SZ * SZ; i++)
    vcount += visited[i];
  return vcount;
}

static inline long vcount(u8 *visited) {
  long v = 0;
  for (int i = 0; i < SZ * SZ; i++) {
    if (visited[i])
      v++;
  }
  return v;
}

typedef struct pos2dv {
  int x, y, right_turns;
} pos2dv;

// distinct visits, but allow 3 illegal right turns
long distinct_visit_count_right(char *grid) {
  u8 visited[SZ*SZ] = {0};
  queue q = initq(pos2dv);
  pos2dv n = {0};
  enq(q, n);
  bool loop_entered = false;
  pos2d loop;
  long max_visited = 0;
  while (q.size) {
    n = deq(q, pos2dv);
    visited[IDX(n)] += 1;
    //printf("(%d,%d) visited %d, right turns: %d\n", n.x,n.y, n.visited[IDX(n)], n.right_turns);
    if (visited[IDX(n)] == 1 || n.x == 0 || n.y == 0 || n.x == SZ-1 || n.y == SZ-1) {
      // first visit or edges, go forward as normal
      pos2dv n1 = n;
      next_pos(&n1.x, &n1.y, grid[IDX(n)]);
      enq(q, n1);
    } else if (n.right_turns < 3) {
      if (n.x > 0 && n.x < SZ - 1 && n.y > 0 && n.y < SZ - 1) {
        // revisiting road, make right turn
        pos2dv rt = n;
        next_pos(&rt.x, &rt.y, right_turn(grid[IDX(n)]));
        rt.right_turns++;
        enq(q, rt);
      }
    }
  }

  freeq(&q);
  return vcount(visited);
}

void puzzle5(str in) {
  char grid[SZ * SZ];
  int x = 0, y = 0;
  while (in.len) {
    if (in.data[0] == '\n') {
      x = 0;
      y++;
    } else {
      grid[(y * SZ) + x] = in.data[0];
      x++;
    }
    in = str_drop(in,1);
  }

  long part1 = distinct_visit_count(0,0,grid);
  printf("Part1: %ld\n", part1); // 201

  // Part2, try changing 1 pos
  long part2 = part1;
  for (int x = 1; x < SZ-1; x++) {
    for(int y = 1; y < SZ-1; y++) {
      char orig = grid[y * SZ + x];
      for (int d = 0; d < 4; d++) {
        if (orig != dirs[d]) {
          // try this change
          grid[y * SZ + x] = dirs[d];
          long vc = distinct_visit_count(0,0,grid);
          if(vc > part2) part2 = vc;
        }
      }
      grid[y*SZ+x] = orig;
    }
  }
  printf("Part2: %ld\n", part2); // 237

  printf("part3 no changes %ld\n", distinct_visit_count_right(grid));

  // Part3, change 1 + allow 3 illegal right turns (max 4 visits to a street)
  long part3 = part1;
  for (int x = 1; x < SZ-1; x++) {
    for(int y = 1; y < SZ-1; y++) {
      char orig = grid[y * SZ + x];
      for (int d = 0; d < 4; d++) {
        if (orig != dirs[d]) {
          // try this change
          grid[y * SZ + x] = dirs[d];
          long vc = distinct_visit_count_right(grid);
          if (vc > part3) {
            part3 = vc;
          }
        }
      }
      grid[y*SZ+x] = orig;
    }
  }
  printf("Part3: %ld\n", part3);
}

#undef SZ
#undef IDX

/* Puzzle 6: Gears and Lights */

#ifndef EXAMPLE
#define W 200
#define H 100
#endif
#ifdef EXAMPLE
#define W 20
#define H 10
#endif

#define GRID(x, y) grid[((y) * W + (x))]
#define ROT(x, y) rot[((y) * W + (x))]

typedef struct pos2dr {
  int x, y;
  char rot;
} pos2dr;

void p6_grid(str in, char *grid, int *startx, int *starty, pos2d *bluetooth) {
  int x = 0, y = 0;
  while (in.len) {
    char ch = in.data[0];
    if (ch == '\n') {
      y++;
      x = 0;
    } else {
      GRID(x, y) = ch;
      if (ch == 'S') {
        *startx = x;
        *starty = y;
      } else if (ch >= 'a' && ch <= 'z') { // bluetooth from
        bluetooth[(ch - 'a') * 2 + 0] = (pos2d){.x = y, .y = y};
      } else if (ch >= 'A' && ch <= 'Z') { // bluetooth to
        bluetooth[(ch - 'A') * 2 + 1] = (pos2d){.x = x, .y = y};
      }
      x++;
    }
    in = str_drop(in, 1);
  }
}

u64 lights_number(char *grid, char *rot) {
  u64 number = 0;
  bool first = true;
  // go through lights
  for (int ly = 0; ly < H; ly++) {
    for (int lx = 0; lx < W; lx++) {
      if(GRID(lx,ly) != '*') continue;
      pos2d light = (pos2d){.x = lx, .y = ly};
      for (int y = light.y - 1; y <= light.y + 1; y++) {
        if(y < 0 || y >= H) continue;
        for (int x = light.x - 1; x <= light.x + 1; x++) {
          if(x < 0 || x >= W) continue;
          if ((x == light.x) + (y == light.y) != 1)
            continue;
          if (ROT(x, y) == 'R') {
            printf("light (%d,%d) is HIGH\n", light.x, light.y);
            if(!first) number = number << 1;
            number |= 1;
            first = false;
            //goto next;
          } else if (ROT(x, y) == 'L') {
            printf("light (%d,%d) is LOW\n", light.x, light.y);
            if (!first)
              number = number << 1;
            first = false;
            //goto next;
          }
        }
      }
    next: {}
    }
  }
  return number;
}

bool is_prime(int n) {
  for (int i = 2; i < n; i++) {
    if(n%i == 0) return false;
  }
  return true;
}

int gears_cache[W * H] = {0};

int number_of_gears(char *grid, pos2d bt, pos2d *bluetooth) {
  if (gears_cache[bt.y * W + bt.x]) {
    return gears_cache[bt.y*W+bt.x];
  }
  printf("count number of gears from (%d,%d)  => ", bt.x, bt.y);
  bool *visited = calloc(W*H, 1);
  bool prime = true;
  int num_gears = 0;
  queue count = initq(pos2d);
  visited[bt.y*W+bt.x] = 1;
  enq(count, bt);
  while (count.size) {
    pos2d p = deq(count, pos2d);
    // printf("  counting gears %d at (%d,%d)\n", num_gears, p.x , p.y);
    if (!visited[p.y * W + p.x])
      num_gears++;
    visited[p.y*W+p.x] = true;

    for (int y = p.y - 1; y <= p.y + 1; y++) {
      if (y < 0 || y >= H)
        continue;
      for (int x = p.x - 1; x <= p.x + 1; x++) {
        if (x < 0 || x >= W || ((x == p.x) + (y == p.y)) != 1 || visited[y*W+x])
          continue; // no out of bounds, diagonals or self
        if (GRID(x, y) == '3' || GRID(x, y) == '#') {
          p = (pos2d){.x = x, .y=y};
          enq(count, p);
        }
      }
    }
  }
  free(visited);
  freeq(&count);
  printf("%d\n", num_gears);
  gears_cache[bt.y*W+bt.x] = num_gears;
  return num_gears;
}

void puzzle6(str in) {
  #ifdef EXAMPLE
  in = str_constant(";&%,&/<.%~&|-!-;-+`.\n"
                    "=#######:@#=*3333,%!\n"
                    "@*+;|.|####.!3,33A&^\n"
                    "-<a|*!~#`!#~`3*-3|/;\n"
                    "S##########*@/!`-|`-\n"
                    ",,|@:#./,@#,,@B=@!%@\n"
                    "<3C!*#`~=*#;./333*.@\n"
                    "%3@&/#*:`~#^|/+3<!&=\n"
                    "|33*><:b###<<c333*~|\n"
                    "<&&@/:!|``:/:&:&&`,&");
  #endif
  char grid[W*H] = {0};
  char rot[W*H] = {0};
  pos2d bluetooth[26*2] = {0}; // jump positions [(bt-'a')*2+0] = form, +1 is to
  int startx, starty;
  p6_grid(in, grid, &startx, &starty, bluetooth);

  // Start from start pos, and flood fill the L/R with a queue
  queue fill = initq(pos2dr);
  pos2dr p = (pos2dr){.x = startx, .y = starty, .rot = 'L'};
  enq(fill, p);
  while (fill.size) {
    p = deq(fill, pos2dr);
    ROT(p.x, p.y) = p.rot;
    for (int y = p.y - 1; y <= p.y + 1; y++) {
      if(y < 0 || y >= H) continue;
      for (int x = p.x - 1; x <= p.x + 1; x++) {
        if(x < 0 || x >= W) continue;
        if((x == p.x)+(y == p.y) != 1) continue;
        if (GRID(x, y) == '#' && ROT(x,y) == 0) {
          pos2dr p1 = (pos2dr){.x=x, .y=y, .rot=(p.rot == 'L' ? 'R' : 'L')};
          enq(fill, p1);
        }
      }
    }
  }
  freeq(&fill);
  u64 number = lights_number(grid,rot);

  printf("Part1: %llu\n", number);

  /* Part2: a-z is bluetooth which jumps to corresponding A-Z, '3' is also gears */
  bzero(rot, W*H);
  fill = initq(pos2dr);
  p = (pos2dr){.x = startx, .y = starty, .rot = 'L'};
  enq(fill, p);
  while (fill.size) {
    p = deq(fill, pos2dr);
    ROT(p.x, p.y) = p.rot;
    //printf("(%d,%d) = %c\n", p.x, p.y, p.rot);
    for (int y = p.y - 1; y <= p.y + 1; y++) {
      if(y < 0 || y >= H) continue;
      for (int x = p.x - 1; x <= p.x + 1; x++) {
        if(x < 0 || x >= W) continue;
        if ((x == p.x) + (y == p.y) != 1)
          continue;
        if(ROT(x,y) != 0) continue;
        if (GRID(x, y) == '#' || GRID(x,y) == '3') {
          pos2dr p1 = (pos2dr){.x=x, .y=y, .rot=(p.rot == 'L' ? 'R' : 'L')};
          enq(fill, p1);
        } else if (GRID(x, y) >= 'a' && GRID(x, y) <= 'z') {
          pos2d to = bluetooth[(GRID(x, y) - 'a') * 2 + 1];
          if(ROT(to.x,to.y) == 0) {
            printf("bluetooth jump '%c' (%d,%d) => (%d,%d)\n", GRID(x, y), x, y,
                   to.x, to.y);
            pos2dr p1 = (pos2dr){.x=to.x, .y=to.y, .rot=p.rot}; //(p.rot == 'L' ? 'R' : 'L')};
            enq(fill, p1);
          }
        }
      }
    }
  }
  freeq(&fill);
  number = lights_number(grid,rot);
  printf("Part2: %llu\n", number);

  /* Part3: only jump if to location contains non-prime count of gears */
  bzero(rot, W * H);
  fill = initq(pos2dr);
  p = (pos2dr){.x = startx, .y = starty, .rot = 'L'};
  enq(fill, p);
  while (fill.size) {
    p = deq(fill, pos2dr);
    ROT(p.x, p.y) = p.rot;
    //printf("(%d,%d) = %c\n", p.x, p.y, p.rot);
    for (int y = p.y - 1; y <= p.y + 1; y++) {
      if(y < 0 || y >= H) continue;
      for (int x = p.x - 1; x <= p.x + 1; x++) {
        if(x < 0 || x >= W) continue;
        if (((x == p.x) + (y == p.y)) != 1)
          continue;
        if(ROT(x,y) != 0) continue;
        if (GRID(x, y) == '#' || GRID(x,y) == '3') {
          pos2dr p1 = (pos2dr){.x=x, .y=y, .rot=(p.rot == 'L' ? 'R' : 'L')};
          enq(fill, p1);
        } else if (GRID(x, y) >= 'a' && GRID(x, y) <= 'z') {
          pos2d to = bluetooth[(GRID(x, y) - 'a') * 2 + 1];
          if (ROT(to.x, to.y) == 0) {
            ROT(to.x, to.y) = GRID(to.x,to.y);
            printf("bluetooth jump '%c' (%d,%d) => (%d,%d)\n", GRID(x, y), x, y,
                   to.x, to.y);
            int n = number_of_gears(grid, to, bluetooth);
            if (!is_prime(n)) {
              printf("  %c bt connection has %d gears => going\n", GRID(x,y), n);
              pos2dr p1 = (pos2dr){.x=to.x, .y=to.y, .rot=p.rot}; //(p.rot == 'L' ? 'R' : 'L')};
              enq(fill, p1);
            } else {
              printf("  %c bt connection has %d gears, which is prime => not going\n", GRID(x,y), n);
            }
          }
        }
      }
    }
  }
  number = lights_number(grid,rot);
  printf("Part3: %llu\n", number);

  /* debug: print the relevant grid */
    for (int y = 0; y < H; y++) {
    for (int x = 0; x < W; x++) {
      char ch = GRID(x, y);
      if (ROT(x, y)) {
        if (GRID(x, y) >= 'A' && GRID(x, y) <= 'Z')
          printf("\x1b[44m%c\x1b[0m", ROT(x, y));
        else printf("\x1b[41m%c\x1b[0m", ROT(x, y));
      }
      else if (ch == 'S' || ch == '*' || (ch >= 'a' && ch <= 'z') ||
               (ch >= 'A' && ch <= 'Z'))
        printf("%c", ch);
      else if (ch == '#' || ch == '3')
        printf("%c", ch);
      else
        printf(" ");
    }
    printf("|\n");
    }
}

#undef GRID
#undef ROT
#undef W
#undef H

/* Puzzle 7: Ross's Pet Snake */

EQ_FN(pos2d_eq, pos2d, a->x == b->x && a->y == b->y);

void puzzle7(str lines) {
  pos2d *sushi = NULL;
  str line, moves = {0};
  while (str_each_line(&lines, &line)) {
    long sx, sy;
    if(line.len == 0) continue;
    if (!moves.len) {
      moves = line;
    } else if (str_scan("%ld,%ld", line, &sx, &sy)) {
      pos2d s = (pos2d){.x = sx, .y = sy};
      arrpush(sushi, s);
    } else {
      goto badline;
    }
  }
  /* Part 1: how many sushi eaten after 2500 moves, note Y increases up! */
  pos2d snake = {0};
  int eat = 0;
  for (int i = 0; i < 2500; i++) {
    switch (moves.data[i]) {
    case '^':
      snake.y++;
      break;
    case 'v':
      snake.y--;
      break;
    case '<':
      snake.x--;
      break;
    case '>':
      snake.x++;
      break;
    }
    if(sushi[eat].x == snake.x && sushi[eat].y == snake.y) eat++;
  }
  printf("Part1: %d\n", eat);


  /* Part 2: snake grows when eating, how long is it when it dies by moving on
   * itself */
  pos2d *body = NULL;
  pos2d head = {0};
  arrpush(body, head);
  int m = 0;
  eat = 0;
  while (1) {
    // head is always the last item
    head = body[arrlen(body)-1];
    pos2d p;
    switch (moves.data[m++]) {
    case '^':
      p = (pos2d){.x = head.x, .y = head.y + 1};
      break;
    case 'v':
      p = (pos2d){.x = head.x, .y = head.y - 1};
      break;
    case '<':
      p = (pos2d){.x = head.x - 1, .y = head.y};
      break;
    case '>':
      p = (pos2d){.x = head.x + 1, .y = head.y};
      break;
    }

    if (sushi[eat].x == p.x && sushi[eat].y == p.y) {
      arrpush(body, p);
      eat++;
    } else {
      arrdel(body, 0); // remove tail
      for (int i = 0; i < arrlen(body); i++) {
        if(body[i].x == p.x && body[i].y == p.y) goto part2;
      }
      arrpush(body, p);
    }

  }
 part2:
  printf("Part 2: %d\n", eat+1);

  /* Part 3: snake cuts itself at point it would eat */
  arrsetlen(body, 0);
  head = (pos2d){0};
  arrpush(body, head);
  eat = 0;
  int eat_itself=0;
  for (m = 0; m < moves.len; m++) {
     // head is always the last item
    head = body[arrlen(body)-1];
    pos2d p;
    switch (moves.data[m]) {
    case '^':
      p = (pos2d){.x = head.x, .y = head.y + 1};
      break;
    case 'v':
      p = (pos2d){.x = head.x, .y = head.y - 1};
      break;
    case '<':
      p = (pos2d){.x = head.x - 1, .y = head.y};
      break;
    case '>':
      p = (pos2d){.x = head.x + 1, .y = head.y};
      break;
    }

    if (eat < arrlen(sushi) && sushi[eat].x == p.x && sushi[eat].y == p.y) {
      arrpush(body, p);
      eat++;
    } else {
      arrdel(body, 0); // remove tail
      for (int i = 0; i < arrlen(body); i++) {
        if (body[i].x == p.x && body[i].y == p.y) {
          // delete body 0..i (inclusive), plus don't grow
          //printf(" eat itself! 0..%d\n", i);
          arrdeln(body, 0, i+2);
          eat_itself++;
          break;
        }
      }
      arrpush(body, p);
    }

    /* draw */
    char data[32*32] = {0};
    for (int i = 0; i < arrlen(body); i++) {
      pos2d p1 = body[i];
      data[p1.y*32+p1.x] = (i==arrlen(body)-1 ? 'S' : '#');
    }
    if(eat < arrlen(sushi))
      data[sushi[eat].y * 32 + sushi[eat].x] = '@';
    for (int y = 0; y < 32; y++) {
      printf("|");
      for (int x = 0; x < 32; x++) {
        char ch = data[(31-y)*32+x];
        printf("%c", ch ? ch : '.');
      }
      printf("|\n");
    }
    printf("+--------------------------------+ (%d/%d) len: %zu, eat self: %d\n", m, (int)moves.len, arrlen(body), eat_itself);
  }
  printf("Part 3: %d\n", (int)arrlen(body)*eat_itself);

  return;
  badline:
  fprintf(stderr, "Bad line: %.*s", (int)line.len, line.data);
}

/* Puzzle 8: Digital Stoat evolution */

typedef struct stoat_rule {
  // for part 1
  u8 stoat; // which stoat this is for
  u8 count[10]; // how many stoats ('A'=0 ... 'J'=9)

  // for part 2
  u8 stoat_pair; // for this pair
  u8 between[5]; // what to insert between
  u8 num_between; // how items in between
} stoat_rule;

// calculate pair index for 2 stoats
// letters A (0) through J (9),
#define LETTERS 10
#define PAIR(a, b) ((a) * LETTERS + (b))
#define SIZE (LETTERS * LETTERS)
#define LEFT(pair) ('A' + ((pair) / LETTERS))
#define RIGHT(pair) ('A' + ((pair) % LETTERS))
#define FLIP(pair) PAIR((pair) % LETTERS, (pair) / LETTERS)

stoat_rule *parse_stoat_rules(str lines) {
  str line;
  stoat_rule *rules = NULL;
  while (str_each_line(&lines, &line)) {
    u8 stoats[7];
    int idx = 0;
    while (line.len) {
      char ch = line.data[0];
      if (ch >= 'A' && ch <= 'J') {
        stoats[idx++] = ch-'A';
      }
      line = str_drop(line, 1);
    }

    stoat_rule r = {0};

    // part1: simple count rules
    r.stoat = stoats[0];
    for (int i = 1; i < idx; i++) {
      r.count[stoats[i]]++;
    }

    // part2: pair rules
    r.stoat_pair = PAIR(stoats[0], stoats[1]);
    for (int i = 2; i < idx; i++) {
      r.between[i - 2] = stoats[i];
      r.num_between = i - 1;
    }
    arrpush(rules, r);
  }
  return rules;
}

void stoat_evolve1(long *from, long *to, stoat_rule *rules) {
  bzero(to, sizeof(long) * 10);
  for (int i = 0; i < 10; i++) {
    for (int r = 0; r < arrlen(rules); r++) {
      if (rules[r].stoat == i) {
        for (int e = 0; e < 10; e++) {
          to[e] += from[i] * rules[r].count[e];
        }
        break;
      }
    }
  }
}

void stoat_evolve2(long *from, long *to, stoat_rule *rules, u8 *start_pair,
                   u8 *end_pair) {
  u8 start_pair_orig = *start_pair;
  u8 end_pair_orig = *end_pair;
  // memcpy(to, from, sizeof(long) * SIZE);
  bzero(to, sizeof(long) * SIZE);
  for (int a = 0; a < 10; a++) {
    for (int b = 0; b < 10; b++) {
      u8 pair = PAIR(a, b);
      long count = from[pair];
      if (!count)
        continue; // no entries of this pair, no need to search rules
      for (int r = 0; r < arrlen(rules); r++) {
        stoat_rule rule = rules[r];
        if (rule.stoat_pair == pair || rule.stoat_pair == FLIP(pair)) {
          /*printf("(%ld) pair %c %c matches rule: %c <", count, LEFT(pair), RIGHT(pair), LEFT(rule.stoat_pair));
          for (int n = 0; n < rule.num_between; n++)
            printf(" %c", 'A' + rule.between[n]);
            printf(" > %c\n", RIGHT(rule.stoat_pair));*/
          // intersperse between numbers
          u8 p1 = a, p2, target_pair;
          for (int j = 0; j < rules[r].num_between; j++) {
            p2 = rule.between[j];
            target_pair = PAIR(p1, p2);
            if (j == 0 && pair == start_pair_orig) {
              *start_pair = target_pair;
            }
            to[target_pair] += count;
            p1 = p2;
          }
          // last one with b
          target_pair = PAIR(p1, b);
          if (pair == end_pair_orig) {
            *end_pair = target_pair;
          }
          to[target_pair] += count;
          break;
        }
      }
    }
  }
}

long stoat_count2(long *stoats) {
  long counts[LETTERS]  = {0};
  for (int p = 0; p < SIZE; p++) {
    counts[p / LETTERS] += stoats[p];
    counts[p % LETTERS] += stoats[p];
  }
  long total = 0;
  for (int i = 0; i < 10; i++)
    total += counts[i]/2;
  return total;
}

void puzzle8(str lines) {
#ifdef EXAMPLE
  lines = str_constant("A A C\n"
                       "A B C\n"
                       "A C B\n"
                       "B B A B A\n"
                       "B C B A\n"
                       "C C B B");
#endif
  stoat_rule *rules = parse_stoat_rules(lines);

  // Part 1: just count how many of each letter there are
  long stoat[10] = {1, 1}; // single A and B
  long evolved[10];
  int rounds = 7;
  while (rounds--) {
    stoat_evolve1(stoat, evolved, rules);
    memcpy(stoat, evolved, sizeof(long)*10);
  }

  long total = 0;
  for (int i = 0; i < 10; i++)
    total += stoat[i];
  printf("Part1: %ld\n", total);

  /* Part 2: rules are for pairs, count each type of pair
   * eg. rule B B A B A means insert "ABA" between each "BB"
   * B A B A B => 2 BA, 2 AB pairs
   *
   * NOTE:
   * we actually didn't need to keep track of start/end pairs at all ¯\_(ツ)_/¯
   */
  long pairs[SIZE] = {0}, pairs_evolved[SIZE];
  u8 pair_ab = PAIR(0, 1);
  u8 start_pair = pair_ab, end_pair = pair_ab;
  pairs[pair_ab] = 1; // single AB pair
  rounds = 0;
  while (1) {
    rounds++;
    stoat_evolve2(pairs, pairs_evolved, rules, &start_pair, &end_pair);
    memcpy(pairs, pairs_evolved, sizeof(long) * SIZE);
    if (rounds == 7) {
      printf("Part2: %ld\n", stoat_count2(pairs) + 2);
    } else if (rounds == 21) {
      printf("Part3: %ld\n", stoat_count2(pairs) + 2);
      break;
    }
  }
}
#undef PAIR
#undef FLIP
#undef LEFT
#undef RIGHT
#undef LETTERS
#undef SIZE


/* Puzzle 9: Thinking With Mazes */

#define W 81
#define H 81
#define SIZE W*H
#define GRID(x, y) grid[(y) * W + (x)]

bool p6_can_move(void *gridptr, int from_x, int from_y, int to_x, int to_y) {
  char *grid = (char *)gridptr;
  if (to_x < 0 || to_x >= W)
    return false;
  if (to_y < 0 || to_y >= H)
    return false;
  if (((from_x == to_x) + (from_y == to_y)) != 1)
    return false;
  return (GRID(to_x,to_y) != '#');
}

void move(int d, int from_x, int from_y, int *to_x, int *to_y) {
  switch (d) {
  case 0:
    *to_x = from_x;
    *to_y = from_y - 1;
    break;
  case 1:
    *to_x = from_x + 1;
    *to_y = from_y;
    break;
  case 2:
    *to_x = from_x;
    *to_y = from_y + 1;
    break;
  case 3:
    *to_x = from_x - 1;
    *to_y = from_y;
    break;
  }
}

#define DISTANCE(gp1,gp2) (labs((gp1.x)-(gp2.x))+labs((gp1.y)-(gp2.y)))

gridpos p6_teleport_coords[24]; // teleport or portal gun search nodes, reused

void p6_teleport(void *gridptr, gridpos from, gridpos **coords, size_t *count) {
  char *grid = (char*)gridptr;
  // try teleporting in each dir
  size_t c = 0; // number of teleportable locs found
  *coords = p6_teleport_coords;

  for (int i = 0; i < 4; i++) {
    int x,y, nx = from.x, ny = from.y;
    do {
      x = nx;
      y = ny;
      move(i, x, y, &nx, &ny);
    } while (nx >= 0 && nx < W && ny >= 0 && ny < H && GRID(nx, ny) != '#');
    if ((x != from.x || y != from.y) &&
        (labs(x - from.x) > 1 || labs(y - from.y) > 1)) {
      // found teleportable location
      p6_teleport_coords[c] = (gridpos){.x = x, .y=y, .steps=from.steps+1};
      c++;
    }
  }
  *count = c;
}

// u64 user data to represent portals
// 32 bits for each portal
// 8 bit x, 8 bit y, 2 bits for facing direction (0 - 3)

// get portal 0 or 1 from user data
#define PORTAL(n, p) ((n) ? (p) : ((p) >> 32))

// get x,y or facing direction
#define PX(p) ((p) >> 10)
#define PY(p) (((p) >> 2) & 0xff)
#define PD(p) (p & 0b11)

#define MAKE_PORTAL(x, y, p) (((x) << 10) + ((y) << 2) + (p))
#define MAKE_PORTALS(x1, y1, p1, x2, y2, p2)                                   \
  (((u64)MAKE_PORTAL((x1), (y1), (p1)) << 32) + MAKE_PORTAL((x2), (y2), (p2)))

bool portal_passable(gridpos from, u32 portal) {
  int px = PX(portal);
  int py = PY(portal);
  return ((px == from.x && labs(py - from.y) == 1) ||
          (py == from.y && labs(px - from.x) == 1));
}

void print_gridpos(gridpos p) {
  u32 orange = PORTAL(0, p.user);
  u32 blue = PORTAL(1, p.user);
  printf("<<%d steps at: (%d,%d), orange: (%d,%d),f=%d, blue: (%d,%d),f=%d>>\n",
         p.steps, p.x, p.y, PX(orange), PY(orange), PD(orange),
         PX(blue), PY(blue), PD(blue));

}
void p6_portal_guns(void *gridptr, gridpos from, gridpos **coords, size_t *count) {
  char *grid = (char*)gridptr;
  // If we can move more than 1 in a single direction, use portal gun to get
  // there. Never use portal gun if it costs more than walking to the position.
  // If the cost is the same, use portal gun (to bring the other portal opening
  // with us).
  size_t c = 0; // number of teleportable locs found
  *coords = p6_teleport_coords;

  u32 p0 = PORTAL(0, from.user);
  u32 p1 = PORTAL(1, from.user);

  //  printf("AT (%d,%d), steps: %d\n", from.x, from.y, from.steps);
  //printf("  Orange (0) portal (%d,%d) facing %d, passable? %d\n", PX(p0), PY(p0), PD(p0), portal_passable(from, p0));
  //printf("    Blue (1) portal (%d,%d) facing %d, passable? %d\n", PX(p1), PY(p1), PD(p1), portal_passable(from, p1));

  for (int i = 0; i < 4; i++) {
    gridpos at, next=from;
    do {
      at.x = next.x;
      at.y = next.y;
      move(i, at.x, at.y, &next.x, &next.y);
    } while (next.x >= 0 && next.x < W && next.y >= 0 && next.y < H && GRID(next.x, next.y) != '#');
    int dist = DISTANCE(from, at);
    if (dist > 1) {
      // if we have portal next to us, we can move dist=2, otherwise dist must
      // be over that
      u32 here = portal_passable(from, p0)   ? p0
                 : portal_passable(from, p1) ? p1
                                             : 0;
      if (!here) {
        // no portal next to me, must have distance of over 2 to be worth it
        if (dist > 2) {
          // check that we have a wall
          gridpos wall;
          int wall_dir = -1;
          for (int d = 0; d < 4; d++) {
            move(d, from.x, from.y, &wall.x, &wall.y);
            if (GRID(wall.x, wall.y) == '#') {
              wall_dir = d;
              break;
            }
          }
          if(wall_dir != -1) {
            // printf("portaling from (%d,%d) to (%d,%d) by shooting both "
            //       "(dist=%d)\n",
            //       from.x, from.y, at.x, at.y, dist);
            gridpos new_pos = (gridpos){.x = at.x, .y = at.y, .steps = from.steps + 3};
            int px, py;
            move(i, at.x, at.y, &px, &py); // position of portal on the wall
            new_pos.user = MAKE_PORTALS(wall.x, wall.y, ((wall_dir + 2) % 4),
                                        px, py, ((i+2)%4));
            p6_teleport_coords[c] = new_pos;
            //print_gridpos(new_pos);
            c++;
          }
        }
      } else {
        //printf("portaling from (%d,%d) to (%d,%d) using existing portal "
        //       "(dist=%d)\n",
        //       from.x, from.y, at.x, at.y, dist);
        int px, py;
        gridpos new_pos =
            (gridpos){.x = at.x, .y = at.y, .steps = from.steps + 2};
        move(i, at.x, at.y, &px, &py);
        new_pos.user =
            MAKE_PORTALS(PX(here), PY(here), PD(here), px, py, ((i + 2) % 4));
        p6_teleport_coords[c] = new_pos;
        //print_gridpos(new_pos);
        c++;
      }

      // found teleportable location
      //p6_teleport_coords[c] = (gridpos){.x = at.x, .y=at.y, .steps=from.steps+1};
      //c++;
    }
  }
  *count = c;
}


void puzzle9(str input) {
#ifdef EXAMPLE
  input = str_constant("###########\n"
                       "#S#.#...#.#\n"
                       "#.#.#.###.#\n"
                       "#.#.......#\n"
                       "#.#.#.#####\n"
                       "#...#.#..E#\n"
                       "###.#.#.###\n"
                       "#...#.#...#\n"
                       "#.###.#.#.#\n"
                       "#.#.....#.#\n"
                       "###########"); // 19 steps
  /*
    input = str_constant("#######\n"
                         "#S....#\n"
                         "#####.#\n"
                         "#E#.#.#\n"
                         "#.###.#\n"
                         "#.....#\n"
                         "#######"); // 9 steps
*/
#endif
  char grid[SIZE];
  int x = 0, y = 0;
  pos2d start, end;
  while (input.len) {
    char ch = input.data[0];
    switch (ch) {
    case '\n':
      y++;
      x = 0;
      break;
    case 'S':
      start = (pos2d){.x = y, .y = y};
      goto set;
    case 'E':
      end = (pos2d){.x = x, .y = y};
    default: set:
      GRID(x, y) = input.data[0];
      x++;
    }
    input = str_drop(input, 1);
  }

  long shortest = grid4_shortest_distance(grid, W, H, start.x, start.y, end.x,
                                          end.y, p6_can_move, NULL);
  printf("Part1: %ld\n", shortest);

  // part 2 allows teleporting to end of hall in 1 step
  shortest = grid4_shortest_distance(grid, W, H, start.x, start.y, end.x,
                                     end.y, p6_can_move, p6_teleport);
  printf("Part2: %ld\n", shortest);

  // part 3, now with 2 portal guns,
  // x,y and 2 portals (each with x,y and facing dir)
  // consider shooting portal gun if shooting it doesn't cost extra compare to
  // walking (we prefer moving the portal along)
  shortest = grid4_shortest_distance(grid, W, H, start.x, start.y, end.x,
                                     end.y, p6_can_move, p6_portal_guns);
  printf("Part3: %ld\n", shortest);
}
#undef GRID
#undef IDX
#undef W
#undef H
#undef PORTAL
#undef PX
#undef PY
#undef PD
#undef MAKE_PORTAL
#undef MAKE_PORTALS


/* Puzzle 10: The Banena™ Programming Language */

// banenalang instruction codes
typedef enum bains {
  BA_LOAD_IMM = 0,
  BA_MOV, // src reg => dest reg
  BA_ADD, // addition, src reg1, src reg 2 => output reg
  BA_SUB, // substraction
  BA_MUL, // multiplication
  BA_MOD, // module
  BA_INC, // inc src reg by 1
  BA_DEC, // dec src reg by 1
  BA_JMP, // jmp to label
  BA_JZ,  // jmp to label if src reg is zero
  BA_JNZ  // jmp to label if src reg is NOT zero
} bains;

typedef struct baop {
  bains ins;
  u16 args[3];
} baop;

typedef struct bavm {
  u16 reg[16]; // register values
  baop *code;  // code
  u8 *labels;  // label[id] => code idx
} bavm;

int nanana(str *line) {
  int nas = 0;
  while (str_startswith(*line, str_constant("na"))) {
    nas++;
    *line = str_drop(*line, 2);
  }
  return nas;
}

bool skip_ne(str *line) {
  if (str_startswith(*line, str_constant("ne"))) {
    *line = str_drop(*line, 2);
    return true;
  }
  return false;
}
void parse_banena(str lines, bavm *vm) {
  str line;
  vm->code = NULL;
  vm->labels = NULL;
  int ins_num = 0;
  while (str_each_line(&lines, &line)) {
    if (str_startswith(line, str_constant("ba"))) {
      line = str_drop(line,2);
      // instruction
      baop op = (baop){.ins = nanana(&line)};
      int a = 0;
      while (line.len) {
        if (!skip_ne(&line))
          goto badline;
        op.args[a++] = nanana(&line);
      }
      ins_num++;
      arrpush(vm->code, op);
    } else if (str_startswith(line, str_constant("be"))) {
      // label
      line = str_drop(line, 2);
      int id = nanana(&line);
      if (arrlen(vm->labels) <= id)
        arrsetlen(vm->labels, id + 1);
      vm->labels[id] = ins_num;
    } else
      goto badline;
  }
  return;
badline:
  fprintf(stderr, "Bad line: %.*s\n", (int)line.len, line.data);
  exit(1);
}

bool ba_run(bavm *vm, long gas) {
  int pc = 0;
  u16 *r = vm->reg;
  while (pc >= 0 && pc < arrlen(vm->code)) {
     if (!gas)
       return false;
     gas--;
    if(r[13] && r[14] && r[13]%r[14]) return false;

    //
    //printf("[PC: %d] ", pc);
    baop op = vm->code[pc];
    u16 *a = op.args;
    switch (op.ins) {
    case BA_LOAD_IMM:
      //printf("LOAD IMMEDIATE, r[%d] = %d\n", a[1], a[0]);
      r[a[1]] = a[0];
      break;
    case BA_MOV:
      //printf("MOV\n");
      r[a[1]] = r[a[0]];
      break;
    case BA_ADD:
      //printf("ADD r[%d] = r[%d] + r[%d] (%d + %d = %d)\n", a[2], a[0], a[1], r[a[0]], r[a[1]], r[a[0]]+r[a[1]]);
      r[a[2]] = r[a[0]] + r[a[1]];
      break;
    case BA_SUB:
      //printf("SUB r[%d] = r[%d] + r[%d] (%d + %d = %d)\n", a[2], a[0], a[1], r[a[0]], r[a[1]], r[a[0]]+r[a[1]]);
      r[a[2]] = r[a[0]] - r[a[1]];
      break;
    case BA_MUL:
      //printf("MUL r[%d] = r[%d] * r[%d] (%d * %d = %d)\n", a[2], a[0], a[1], r[a[0]], r[a[1]], r[a[0]]*r[a[1]]);
      r[a[2]] = r[a[0]] * r[a[1]];
      break;
    case BA_MOD:
      //printf("MUL r[%d] = r[%d] * r[%d] (%d %% %d = %d)\n", a[2], a[0], a[1],
      //       r[a[0]], r[a[1]], r[a[1]] ? (r[a[0]] % r[a[1]]) : 0);
      r[a[2]] = r[a[1]] ? (r[a[0]] % r[a[1]]) : 0;
      break;
    case BA_INC:
      //printf("INC\n");
      r[a[0]]++;
      break;
    case BA_DEC:
      //printf("DEC\n");
      r[a[0]]--;
      break;
    case BA_JMP:
      //printf("JMP label: %d => %d\n", a[0], vm->labels[a[0]]);
      pc = vm->labels[a[0]];
      continue;
    case BA_JZ:
      //printf("JZ r[%d]=%d, label: %d => %d\n", a[0], r[a[0]], a[1], vm->labels[a[1]]);
      if (!r[a[0]]) {
        pc = vm->labels[a[1]];
        continue;
      }
      break;
    case BA_JNZ:
      //printf("JNZ r[%d]=%d, label: %d => %d\n", a[0], r[a[0]], a[1], vm->labels[a[1]]);
      if (r[a[0]]) {
        pc = vm->labels[a[1]];
        continue;
      }
      break;
    }
    pc++;
  }
  return true;
}

void puzzle10(str lines) {
#ifdef EXAMPLE
  /*  lines = str_constant("banenanena\n"
                       "banenananenana\n"
                       "banenanananenanana\n"
                       "banananenanenananenananana\n"
                       "banananenananananenanananenanananana\n"
                       "bananenananananane");
       //[6, 1, 2, 3, 3, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0] ✅
  */
  /*
  lines = str_constant("banenane\n"
                       "banenananananananananananena\n"
                       "banenananananananananananananananananananananananananan"
                       "ananananananananenana\n"
                       "banenanananananananananananananenanana\n"
                       "banenananananananananananananananananananananananananan"
                       "anananananananananananananenananana\n"
                       "banananenenananane\n"
                       "bananananenenanane\n"
                       "banananananenenanananane\n"
                       "bananananananenenane\n"
                       "banananananananane\n"
                       "banananananananane\n"
                       "bananananananane\n"
                       "banananananananena\n"
                       "banananananananenana\n"
                       "banananananananenanana\n"
                       "banananananananenananana");
  // [3, 11, 34, 14, 39, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0] ✅
  */
  lines = str_constant("banenanane\n"
                       "banananananenenena\n"
                       "banananananenanenanenana\n"
                       "banananananenananenananenanana\n"
                       "banananenanananenanananenananana\n"
                       "banananenananananenananananenanananana\n"
                       "banananenanananananenanananananenananananana\n"
                       "banananenananananananenananananananenanananananana\n"
                       "banananenanananananananenanananananananenananananananana\n"
                       "banananenananananananananenananananananananenanananananananana\n"
                       "banananenanananananananananenanananananananananenananananananananana");
  // [2, 4, 16, 256, 512, 1024, 2048, 4096, 8192, 16384, 32768, 0, 0, 0, 0, 0] ✅
#endif
  bavm vm = {0};
  parse_banena(lines, &vm);
  ba_run(&vm, 99999999);
  printf("Part1: %d\n", vm.reg[0]);

  int out_of_gas = 0;
  for (u16 i = 0; i < 100; i++) {
    bzero(vm.reg, sizeof(u16) * 16);
    vm.reg[0] = i;
    if(!ba_run(&vm, 5000000)) out_of_gas++;
  }
  printf("Part2: %d\n", out_of_gas);


  // Brute force way (took 28 minutes on M4 macbook :D)
  // could make it faster to launch a threads for each j value
  out_of_gas = 0;
  for (int i = 0; i <= 65535; i++) {
    //printf("i=%d\n", i);
    u16 j = 0;
    for (u16 j = 0; j < 16; j++) {
      bzero(vm.reg, sizeof(u16) * 16);
      vm.reg[0] = i;
      vm.reg[1] = j;

      if (!ba_run(&vm, 5000000)) {
        /*printf("out of gas, r0: %03d, r1: %03d, output regs: [", i, j);
        for (int r = 0; r < 16; r++) {
          if(r)printf(", ");
          printf("%06d", vm.reg[r]);
        }
        printf("]\n");*/
        out_of_gas++;
      } else {
        /*printf("enough gas, r0: %03d, r1: %03d, output regs: [", i, j);
        for (int r = 0; r < 16; r++) {
          if(r)printf(", ");
          printf("%06d", vm.reg[r]);
        }
        printf("]\n");*/
      }
    }
  }
  printf("Part3: %d\n", out_of_gas);
}

/* Puzzle 11: Humongous trees */

// start at x=100 and can grow 100 units either side
#define W 201
// start at y=100 and can grow up 100 units
#define H 101

typedef enum tree_seg_type { NONE, SPROUT, STEM } tree_seg_type;
typedef struct tree_seg {
  tree_seg_type type;
  union {
    u8 id; // id, if sprout
    u8 height; // cache the height if stem
  };
} tree_seg;

typedef struct tree_dna {
  tree_seg left, up, right, at;
} tree_dna;


typedef struct tree {
  tree_dna *dna; // keyed by id
  tree_seg *grid; // the tree data
  int min_x, min_y, max_x, max_y; // keep track of growth limits
} tree;

tree_seg seg_at(str line, int p) {
  if (line.data[p] == 'X') {
    return (tree_seg){.type = NONE, .height = 1};
  } else {
    return (tree_seg){.type = SPROUT, .id = ((line.data[p]-'0')*10 + (line.data[p+1]-'0'))};
  }
}

tree *parse_trees(str lines_in) {
  str *lines = str_lines(lines_in);
  tree *trees = NULL;

  for (int i = 0; i < arrlen(lines) / 3; i++) {
    tree t = {0};
    str line_up = lines[i * 3 + 0];
    str line = lines[i * 3 + 1];

    int p = 4; // start at the dna ID position
    while (line.len > p) {
      tree_seg at = seg_at(line, p);
      tree_seg up = seg_at(line_up, p);
      tree_seg left = seg_at(line, p - 4);
      tree_seg right = seg_at(line, p + 4);
      if (arrlen(t.dna) <= at.id)
        arrsetlen(t.dna, at.id + 1);
      t.dna[at.id] =
        (tree_dna){.left = left, .up = up, .right = right, .at = at};
      //printf("tree %d has dna:\n", i);
      //print_tree_dna(t.dna[at.id]);
      p += 12; // go to next dna ID
    }

    arrpush(trees, t);
  }
  return trees;
}

#define IDX(x, y) ((y) * W + (x))
#define AT(t, x, y) ((t)->grid[IDX((x), (y))])

void tree_grow(tree *t, tree_seg *to, int x, int y, tree_seg seg) {
  tree_seg at = AT(t, x, y);
  if(at.type == STEM) return;
  if (at.type == SPROUT && seg.type == SPROUT && seg.id < at.id)
    return;
  to[IDX(x,y)] = seg;
  if (x < t->min_x)
    t->min_x = x;
  if (x > t->max_x)
    t->max_x = x;
  if (y < t->min_y)
    t->min_y = y;
  if (y > t->max_y)
    t->max_y = y;
}

bool tree_has_enough_energy(tree *t, int *biomass) {
  // go through columns and count stem heights
  int energy = 0;
  int stems = 0;
  int sprouts = 0;
  for (int x = t->min_x; x <= t->max_x; x++) {
    int mul = 3;
    for (int y = t->min_y; y <= t->max_y; y++) {
      tree_seg at = AT(t,x,y);
      if (mul && at.type == STEM) {
        int h = H-y;
        if (h > 10)
          h = 10;
        /*#ifdef DEBUG
        printf(" stem at (%d,%d) has height %d * mul %d => %d energy\n", x, y,
               h, mul, h * mul);
               #endif*/
        int e = h * mul;
        energy += e;
        mul--;
      }
      if (at.type == STEM)
        stems++;
      if (at.type == SPROUT)
        sprouts++;
    }
  }
  bool has_energy = (energy >= (stems + sprouts) * 3);
  /*
    #ifdef DEBUG
  printf("energy %d, 3*(stems %d + sprouts %d) => %d %s", energy, stems,
         sprouts, 3 * (stems + sprouts), has_energy ? "✅" : "❌");
         #endif
  */
  *biomass = stems+sprouts;
  return has_energy;
}

#ifdef DEBUG
#include "raylib.h"
char tree_info[100*32] = {0}; // 100 chars at most for each
#endif

int tree_biomass_at_death(int tree_idx, tree *t) {
  int biomass = 0;
  int age = 0;
  t->grid = calloc(W * H, sizeof(tree_seg));
  tree_seg *grid = calloc(W * H, sizeof(tree_seg));
  if (!t->grid || !grid) {
    fprintf(stderr, "Couldn't alloc tree grids\n");
    exit(1);
  }
  t->min_x = 100;
  t->max_x = 100;
  t->min_y = 100;
  t->max_y = 100;
  t->grid[IDX(100, 100)] = (tree_seg){.type = SPROUT, .id = 0};
  while (1) {
    bool has_energy;

#ifdef DEBUG
#define SZ 7

    BeginDrawing();
    ClearBackground(RAYWHITE);
    has_energy = tree_has_enough_energy(t, &biomass);
    snprintf(&tree_info[tree_idx * 100], 100, "Tree %d, age %d, biomass %d %s", tree_idx,
             age, biomass, has_energy ? "" : "(no energy)");
    for (int row = 0; row < 20; row++) {
      DrawText(&tree_info[row*100], 10, (row+1)*15, 10, BLACK);
    }

    for (int y = t->min_y; y <= t->max_y; y++) {
      for (int x = t->min_x; x <= t->max_x; x++) {
        tree_seg at = AT(t, x, y);
        switch (at.type) {
        case SPROUT:
          DrawRectangle(x * SZ, y * SZ, SZ, SZ, GREEN);
          break;
        case STEM:
          DrawRectangle(x * SZ, y * SZ, SZ, SZ, BROWN);
          break;
        default:
          break;
        }
      }
    }
    EndDrawing();
    #endif

    if(age > 5) {
      has_energy = tree_has_enough_energy(t, &biomass);
      if (age == 100)
        printf(" (dead due to age 100) ");
      if (!has_energy)
        printf(" (dead due to insufficient energy) ");
      if (age == 100 || !has_energy)
        break;
    }

    int min_x = t->min_x, max_x = t->max_x, min_y = t->min_y, max_y = t->max_y;
    memcpy(grid, t->grid, W*H*sizeof(tree_seg));
    for (int y = max_y; y >= min_y; y--) {
      for (int x = max_x; x >= min_x; x--) {
        tree_seg s = AT(t,x,y);
        if (s.type == SPROUT) {
          //printf("growing sprout %d at (%d,%d)\n", s.type, x, y);
          tree_dna d = t->dna[s.id];
          tree_grow(t, grid, x - 1,   y, d.left);
          tree_grow(t, grid, x + 1,   y, d.right);
          tree_grow(t, grid, x, y - 1,   d.up);
          grid[IDX(x,y)] = (tree_seg){.type = STEM, .height=H-y};
        }
      }
    }
    memcpy(t->grid, grid, W*H*sizeof(tree_seg));
    age++;
  }

  free(t->grid);
  free(grid);
  t->grid = NULL;
  return biomass;
}

void puzzle11(str lines) {
#ifdef EXAMPLE
  lines = str_constant("    02          XX          00\n"
                       "01  00  XX  01  01  02  XX  02  XX\n\n");
#endif
#ifdef DEBUG
  InitWindow(1400, 720, "Humongours Trees");
  SetTargetFPS(60);
#endif

  tree *trees = parse_trees(lines);
  int total_biomass = 0;
  for (int i = 0; i < arrlen(trees); i++) {
    printf("Tree %d/%zu: ", (i + 1), arrlen(trees));
    int b = tree_biomass_at_death(i, &trees[i]);
    printf("%d\n", b);
    total_biomass += b;

  }
  printf("Part1: %d\n", total_biomass);
}
#undef IDX

/* Puzzle 12: Bingo Bango Bongo */

typedef struct bingocard {
  u16 n[5 * 5];
  u64 marked; // which are marked index to bit
  u16 bingos; // how many bingos
} bingocard;

typedef struct bingocube {
  u16 n[5 * 5 * 5];
  u64 marked[2]; // 128 bits for marked
  u16 bingos;
} bingocube;

u8 popcount(u64 n) {
  u8 count = 0;
  while (n) {
    n &= (n - 1);
    count++;
  }
  return count;
}

#define MARKED(card, r, c) ((card)->marked & ((u8)1 << ((r) * 5 + (c))))

// mark number, returns number of bingos
void mark(bingocard *card, u16 n) {
  u8 found = 0;
  for (int i = 0; i < 25; i++) {
    if (card->n[i] == n) {
      card->marked |= (u8)1 << i;
      found = 1;
      break;
    }
  }
  // don't bother checking bingos if we didn't have this number, or less than 5 marked
  if (!found || popcount(card->marked) < 5)
    return;

  // check rows/cols
  int bingos = 0;
  u8 bingo_tl = 1; // topleft to bottom right
  u8 bingo_bl = 1; // bottom left to top right
  for (int r = 0; r < 5; r++) {
    u8 bingo_r = 1;
    u8 bingo_c = 1;
    if (!MARKED(card, r, 4 - r)) bingo_bl = 0;
    if (!MARKED(card, r, r)) bingo_tl = 0;
    for (int c = 0; c < 5; c++) {
      if (!MARKED(card, r, c)) bingo_r = 0;
      if (!MARKED(card, c, r)) bingo_c = 0;
      if(!bingo_r && !bingo_c) break;
    }
    if (bingo_r)
      printf("bingo row %d\n", r);
    if (bingo_c)
      printf("bingo col %d\n", r);
    bingos += bingo_r + bingo_c;
  }
  bingos += bingo_tl + bingo_bl;
  card->bingos = bingos;
  printf(" => bingos: %d\n", bingos);
}

#define IDX(x, y, z) ((z) * 25 + (y) * 5 + (x))
#define CUBE_MARKED(c, x, y, z)                                                \
  (IDX((x), (y), (z)) < 64                                                     \
       ? ((c)->marked[0] & (u64)1 << IDX((x), (y), (z)))                       \
       : ((c)->marked[1] & (u64)1 << (IDX((x), (y), (z)) - 64)))

static inline u8 cubecheck(bingocube *cube, int x, int y, int z, int dx, int dy,
                           int dz) {
  for (int i = 0; i < 5; i++) {
    if (!CUBE_MARKED(cube, x, y, z))
      return 0;
    x += dx;
    y += dy;
    z += dz;
  }
  return 1;
}

void markcube(bingocube *cube, u16 n) {
  u8 found = 0;
  for (int x = 0; x < 5; x++) {
    for (int y = 0; y < 5; y++) {
      for (int z = 0; z < 5; z++) {
        u64 idx = IDX(x, y, z);
        if(cube->n[idx] == n) {
          if (idx < 64) {
            cube->marked[0] |= (u64)1<<idx;
          } else {
            cube->marked[1] |= (u64)1<<(idx-64);
          }
          found = true;
          break;
        }
      }
    }
  }
  if (!found || popcount(cube->marked[0]) + popcount(cube->marked[1]) < 5)
    return;
  // take two axis (x,y,z) test all positions if the 3rd one is
  // 6 sides can all have the traditional bingos
  // all "cards" in z-layers or x-layers or y-layers can also have
  // plus 4 3d diagonals

  // or take any position where 1 or the coordinates is zero, and try
  // different deltas
  int bingos = 0;
  for (int x = 0; x < 5; x++) {
    for (int y = 0; y < 5; y++) {
      for (int z = 0; z < 5; z++) {
        if (x == 0) {
          // try left
          bingos += cubecheck(cube, x, y, z, 1, 0, 0);
        }
        if (y == 0) {
          // try down
          bingos += cubecheck(cube, x, y, z, 0, 1, 0);
        }
        if (z == 0) {
          // try deeper
          bingos += cubecheck(cube, x, y, z, 0, 0, 1);
        }
        if (x == 0 && y == 0) {
          // try simple diagonal top left -> bottom right
          bingos += cubecheck(cube, x, y, z, 1, 1, 0);
        }
        if (x == 4 && y == 0) {
          // try simple diagonal top right -> bottom left
          bingos += cubecheck(cube, x, y, z, -1, 1, 0);
        }
        if (y == 0 && z == 0) {
          // try simple diagonal
          bingos += cubecheck(cube, x, y, z, 0, 1, 1);
        }
        if (y == 4 && z == 0) {
          bingos += cubecheck(cube, x, y, z, 0, -1, 1);
        }
        if (x == 0 && z == 0) {
          bingos += cubecheck(cube, x,y,z, 1, 0, 1);
        }
        if (x == 4 && z == 0) {
          bingos += cubecheck(cube,x,y,z,-1,0,1);
        }
      }
    }
  }
  // try 3d diagonals
  bingos += cubecheck(cube, 0, 0, 0, 1, 1, 1);
  bingos += cubecheck(cube, 4, 0, 0, -4, 1, 1);
  bingos += cubecheck(cube, 0, 4, 0, 1, -1, 1);
  bingos += cubecheck(cube, 4, 4, 0, -1, -1, 1);

  cube->bingos = bingos;
}

void puzzle12(str lines) {

  u16 *numbers = NULL; // numbers that are called
  bingocard *cards = NULL;
  bingocube *cubes = NULL;

  str line;
  bool nums = true;
  while (str_each_line(&lines, &line)) {
    if (!line.len) {
      nums = false;
      continue;
    }
    if (nums) {
      while (line.len) {
        long n = str_to_long_rest(line, &line);
        arrput(numbers, (u16)n);
        line = str_ltrim(line);
      }
    } else {
      bingocard c = {0};
      for (int i = 0; i < 25; i++) {
        long n = str_to_long_rest(line, &line);
        c.n[i] = (u16)n;
        line = str_ltrim(line);
      }
      arrput(cards, c);
    }
  }
  // convert cards to cubes as well 5 cards combine to 1 cube,
  // where each card is one Z layer
  for (int i = 0; i < arrlen(cards) / 5; i++) {
    bingocube c = {0};
    for (int z = 0; z < 5; z++) {
      bingocard card = cards[i * 5 + z];
      memcpy(&c.n[z * 25], card.n, sizeof(u16) * 25);
    }
    arrput(cubes, c);
  }


  // Part 1
  u8 part1 = 1, part2 = 0;
  for (int i = 0; i < arrlen(numbers); i++) {
    if(part1 && part2) break;
    u16 n = numbers[i];
    printf("calling %d\n", n);
    if (!part1) {
      u8 has_bingo = 0;
      for (int c = 0; c < arrlen(cards); c++) {
        mark(&cards[c], n);
        if(cards[c].bingos) has_bingo = true;
      }
      if (has_bingo) {
        // some cards have bingos, check sum
        int b = 0;
        for (int c = 0; c < arrlen(cards); c++) {
          if(cards[c].bingos) printf("Card %d has %d bingos\n", c, cards[c].bingos);
          b += cards[c].bingos;
        }
        if (b >= 5) {
          printf("Part1: %d\n", n);
          part1 = 1;
        }
      }
    }
    if (!part2) {
      u8 has_bango = 0;
      for (int c = 0; c < arrlen(cubes); c++) {
        markcube(&cubes[c], n);
        if (cubes[c].bingos)
          has_bango = true;
      }
      if (has_bango) {
        int b = 0;
        for (int c = 0; c < arrlen(cubes); c++) {
          if(cubes[c].bingos) printf("Cube %d has %d bingos\n", c, cubes[c].bingos);
          b += cubes[c].bingos;
        }
        if (b >= 5) {
          printf("Part2: %d\n", n);
          part2 = 1;
        }

      }
    }
  }
}



/* -------------------- */

#define PUZZLE(i)                                                              \
  if (p == i || p == -1) {                                                     \
    puzzles++;                                                                 \
    printf("\n== Puzzle %d ==\n", i);                                          \
    puzzle##i(slurp(i));                                                       \
  }

int main(int argc, char **argv) {
  clock_t start = clock(), end;

  int puzzles=0;
  int p=-1;
  if (argc > 1) {
    p = atoi(argv[1]);
  }
  PUZZLE(1);
  PUZZLE(2);
  PUZZLE(3);
  PUZZLE(4);
  PUZZLE(5);
  PUZZLE(6);
  PUZZLE(7);
  PUZZLE(8);
  PUZZLE(9);
  PUZZLE(10);
  PUZZLE(11);
  PUZZLE(12);
  end = clock();
  printf("\n====\nRan %d puzzle(s) in %ldms\n", puzzles, (end-start)*1000/CLOCKS_PER_SEC);
}
