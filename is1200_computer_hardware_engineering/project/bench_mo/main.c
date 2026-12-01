#include "dtekv-lib.h"

#include "perf.h"

#include "game/gen.h"
#include "game/maze.h"

#define ROOM_SIZE 3
#define MAX_ROOMS_X 80
#define MAX_ROOMS_Y 60
#define SEED 0x9e3779b9u
#define REPEAT 200

static uint8_t room_x[MAX_ROOMS_X + 1];
static uint8_t room_y[MAX_ROOMS_Y + 1];
static uint8_t door_e[MAX_ROOMS_X * MAX_ROOMS_Y];
static uint8_t door_s[MAX_ROOMS_X * MAX_ROOMS_Y];
static uint8_t seen[MAX_ROOMS_X * MAX_ROOMS_Y];
static uint16_t stack[MAX_ROOMS_X * MAX_ROOMS_Y];

/* nothing reads the door tables, so without this the optimiser deletes the
 * measured loop */
static volatile uint32_t sink;

static const uint8_t COLS[] = { 19, 27, 38, 54, 76, 107, 152, 215 };
static const uint8_t ROWS[] = { 14, 20, 28, 40, 57, 80, 113, 160 };
#define SIZES ((int32_t)(sizeof COLS / sizeof COLS[0]))

static int32_t lattice(uint8_t *edge, int32_t cells, int32_t cap) {
    int32_t n = 0, at = 0;

    edge[0] = 0;
    while (at + ROOM_SIZE <= cells && n < cap) {
        at += ROOM_SIZE;
        edge[++n] = (uint8_t)at;
    }
    return n;
}

static void show(const char *label, uint32_t v) {
    print((char *)label);
    print_dec(v);
    print("\n");
}

static void measure(uint8_t cols, uint8_t rows) {
    perf_counters c;
    gen_work work;
    gen_work *g = &work;
    int32_t i, rooms;
    uint32_t sum = 0;

    g->gen_rooms_x = lattice(room_x, cols, MAX_ROOMS_X);
    g->gen_rooms_y = lattice(room_y, rows, MAX_ROOMS_Y);
    g->gen_room_x = room_x;
    g->gen_room_y = room_y;
    g->gen_room_capacity_x = g->gen_rooms_x;
    g->door_e = door_e;
    g->door_s = door_s;
    g->gen_seen = seen;
    g->gen_stack = stack;
    rooms = g->gen_rooms_x * g->gen_rooms_y;

    print("\n=== board ");
    print_dec(cols);
    print(" x ");
    print_dec(rows);
    print(" cells, rooms ");
    print_dec((uint32_t)g->gen_rooms_x);
    print(" x ");
    print_dec((uint32_t)g->gen_rooms_y);
    print(" = ");
    print_dec((uint32_t)rooms);
    print(", working set ");
    print_dec((uint32_t)(5 * rooms));
    print(" B ===\n");

    g->rng_state = SEED;
    door_tree(g);

    g->rng_state = SEED;
    perf_clear();
    for (i = 0; i < REPEAT; i++)
        door_tree(g);
    perf_read(&c);

    for (i = 0; i < rooms; i++)
        sum += (uint32_t)door_e[i] + door_s[i] + seen[i];
    sink = sum;

    show("Cycles: ", c.mcycle);
    show("Instructions: ", c.minstret);
    show("Memory instructions: ", c.mhpmcounter3);
    show("I-cache misses: ", c.mhpmcounter4);
    show("D-cache misses: ", c.mhpmcounter5);
    show("I-cache stalls: ", c.mhpmcounter6);
    show("D-cache stalls: ", c.mhpmcounter7);
    show("Hazard stalls: ", c.mhpmcounter8);
    show("ALU stalls: ", c.mhpmcounter9);
    show("Cycles per call: ", c.mcycle / REPEAT);
    show("Instructions per call: ", c.minstret / REPEAT);
    show("IPC x1000: ", c.minstret ? (c.mcycle ? c.minstret * 1000u / c.mcycle : 0) : 0);
    show("Microseconds per call: ", c.mcycle / 30u / REPEAT);
    print("Checksum: ");
    print_hex32(sum);
    print("\n");
}

int main(void) {
    perf_counters c;
    int32_t i;

    print("\ndoor_tree benchmark, repeats per size: ");
    print_dec(REPEAT);
    print("\n");

    perf_clear();
    perf_read(&c);
    print("\n=== noise floor, clear then read with nothing between ===\n");
    show("Cycles: ", c.mcycle);
    show("Instructions: ", c.minstret);

    for (i = 0; i < SIZES; i++)
        measure(COLS[i], ROWS[i]);

    print("\ndone\n");
    return 0;
}

void handle_interrupt() {}
