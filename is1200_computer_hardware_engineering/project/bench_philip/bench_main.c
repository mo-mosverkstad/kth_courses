#include <stdbool.h>
#include <stdint.h>

#include "bench.h"
#include "game_core/game_session.h"
#include "maze/gen.h"

static game_session_s bench_session;

static const struct {
    const char *name;
    int32_t cols;
    int32_t rows;
} BENCH_PRESETS[] = {
    { "10x10", 10, 10  },
    { "25x20",  25, 20 },
    { "39x29",  39, 29 }
};
#define BENCH_PRESET_COUNT (sizeof(BENCH_PRESETS) / sizeof(BENCH_PRESETS[0]))

int main(void) {
    bench_csv_header();

    for (uint32_t i = 0; i < BENCH_PRESET_COUNT; i++) {
        game_session_init(
            &bench_session,
            BENCH_PRESETS[i].cols,
            BENCH_PRESETS[i].rows
        );
        gen_board(&bench_session.maze, 1);

        bench_counters_s c;
        bench_cnt_clear();
        maze_solver_run(&bench_session.solver, &bench_session.maze);
        bench_cnt_read(&c);

        bench_csv_row("maze_solve", BENCH_PRESETS[i].name, &c);
    }

    return 0;
}

void handle_interrupt(uint32_t cause) {
}
