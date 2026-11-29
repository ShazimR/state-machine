#include "state_machine.h"

static void run_callback(StateAction callback, void* ctx) {
    if (callback != NULL) {
        callback(ctx);
    }
}

StateMachineStatus state_machine_init(StateMachine* machine,
                                      unsigned int initial_state,
                                      const StateTransition* transitions,
                                      size_t num_transitions,
                                      const StateCallbacks* states,
                                      size_t num_states, void* ctx) {
    if (machine == NULL || states == NULL ||
        (transitions == NULL && num_transitions > 0)) {
        return SM_ERR_NULL_PTR;
    }

    if (initial_state >= num_states) {
        return SM_ERR_OUT_OF_BOUNDS;
    }

    machine->num_states = num_states;
    machine->num_transitions = num_transitions;
    machine->state = initial_state;
    machine->states = states;
    machine->transitions = transitions;
    machine->ctx = ctx;

    machine->state = initial_state;
    run_callback(states[initial_state].on_enter, ctx);
    run_callback(states[initial_state].action, ctx);

    return SM_OK;
}

StateMachineStatus state_machine_step(StateMachine* machine,
                                      unsigned int event) {
    if (machine == NULL || machine->states == NULL ||
        (machine->transitions == NULL && machine->num_transitions > 0)) {
        return SM_ERR_NULL_PTR;
    }

    if (machine->state >= machine->num_states) {
        return SM_ERR_OUT_OF_BOUNDS;
    }

    unsigned int next = machine->state;
    for (size_t i = 0; i < machine->num_transitions; ++i) {
        if (machine->transitions[i].state == machine->state &&
            machine->transitions[i].event == event) {
            next = machine->transitions[i].next;
            break;
        }
    }

    if (next >= machine->num_states) {
        return SM_ERR_OUT_OF_BOUNDS;
    }

    if (next != machine->state) {
        run_callback(machine->states[machine->state].on_exit, machine->ctx);
        machine->state = next;
        run_callback(machine->states[next].on_enter, machine->ctx);
    }

    run_callback(machine->states[next].action, machine->ctx);
    return SM_OK;
}
