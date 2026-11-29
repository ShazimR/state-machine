#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include <stddef.h>

typedef enum {
    SM_OK = 0,
    SM_ERR_NULL_PTR,
    SM_ERR_OUT_OF_BOUNDS
} StateMachineStatus;

typedef struct {
    unsigned int state;
    unsigned int event;
    unsigned int next;
} StateTransition;

typedef void (*StateAction)(void* ctx);

/* Omitted callbacks are skipped. Callbacks run synchronously adnd must
 * finish before anoher event is dispatched on the same machine. */
typedef struct {
    StateAction on_enter;
    StateAction action;
    StateAction on_exit;
} StateCallbacks;

typedef struct {
    size_t num_states;
    size_t num_transitions;
    unsigned int state;
    const StateCallbacks* states;
    const StateTransition* transitions;
    void* ctx;
} StateMachine;

/* Calls on_enter, then acion, for the initial state. */
StateMachineStatus state_machine_init(StateMachine* machine,
                                      unsigned int initial_state,
                                      const StateTransition* transitions,
                                      size_t num_transitions,
                                      const StateCallbacks* states,
                                      size_t num_states, void* ctx);

/* A state change runs the old state's on_exit, then the new state's on_enter
 * and action. A self-transition or unmatched event runs only the current
 * state's action. All three cases return SM_OK. */
StateMachineStatus state_machine_step(StateMachine* machine,
                                      unsigned int event);

#endif  // STATE_MACHINE_H
