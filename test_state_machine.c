#include <assert.h>
#include <stdio.h>

#include "state_machine.h"

#ifdef NDEBUG
#error "Build this test with assertions enabled."
#endif

enum { ST_A, ST_B, ST_COUNT };
enum { EV_ADVANCE, EV_STAY, EV_UNMATCHED, EV_INVALID };
typedef enum { ENTER_A, ACTION_A, EXIT_A, ENTER_B, ACTION_B, EXIT_B } Callback;

typedef struct {
    StateMachine machine;
    Callback calls[8];
    size_t count;
} Fixture;

static void record(Fixture* f, Callback call, unsigned int expected_state) {
    assert(f->machine.state == expected_state);
    assert(f->count < sizeof(f->calls) / sizeof(f->calls[0]));
    f->calls[f->count++] = call;
}

static void enter_a(void* ctx) { record(ctx, ENTER_A, ST_A); }
static void action_a(void* ctx) { record(ctx, ACTION_A, ST_A); }
static void exit_a(void* ctx) { record(ctx, EXIT_A, ST_A); }
static void enter_b(void* ctx) { record(ctx, ENTER_B, ST_B); }
static void action_b(void* ctx) { record(ctx, ACTION_B, ST_B); }
static void exit_b(void* ctx) { record(ctx, EXIT_B, ST_B); }

static const StateCallbacks states[ST_COUNT] = {
    [ST_A] = {.on_enter = enter_a, .action = action_a, .on_exit = exit_a},
    [ST_B] = {.on_enter = enter_b, .action = action_b, .on_exit = exit_b},
};

static const StateTransition transitions[] = {
    {ST_A, EV_ADVANCE, ST_B},
    {ST_A, EV_STAY, ST_A},
    {ST_A, EV_INVALID, ST_COUNT}, /* Deliberately one past the last state. */
};

static void initialize(Fixture* f) {
    StateMachineStatus status = state_machine_init(
        &f->machine, ST_A, transitions,
        sizeof(transitions) / sizeof(transitions[0]), states, ST_COUNT, f);
    assert(status == SM_OK);
}

static void test_initial_state(void) {
    Fixture f = {0};
    f.machine.state = ST_B; /* Verify init selects A before calling enter_a. */
    initialize(&f);

    assert(f.machine.state == ST_A);
    assert(f.count == 2);
    assert(f.calls[0] == ENTER_A);
    assert(f.calls[1] == ACTION_A);
}

static void test_state_change(void) {
    Fixture f = {0};
    initialize(&f);
    f.count = 0;

    assert(state_machine_step(&f.machine, EV_ADVANCE) == SM_OK);
    assert(f.machine.state == ST_B);
    assert(f.count == 3);
    assert(f.calls[0] == EXIT_A);
    assert(f.calls[1] == ENTER_B);
    assert(f.calls[2] == ACTION_B);
}

static void test_action_only(unsigned int event) {
    Fixture f = {0};
    initialize(&f);
    f.count = 0;

    assert(state_machine_step(&f.machine, event) == SM_OK);
    assert(f.machine.state == ST_A);
    assert(f.count == 1);
    assert(f.calls[0] == ACTION_A);
}

static void test_invalid_destination(void) {
    Fixture f = {0};
    initialize(&f);
    f.count = 0;

    assert(state_machine_step(&f.machine, EV_INVALID) == SM_ERR_OUT_OF_BOUNDS);
    assert(f.machine.state == ST_A);
    assert(f.count == 0);
}

int main(void) {
    test_initial_state();
    test_state_change();
    test_action_only(EV_STAY);
    test_action_only(EV_UNMATCHED);
    test_invalid_destination();
    puts("All 5 state machine tests passed.");
    return 0;
}
