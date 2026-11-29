#include <stdbool.h>
#include <stdio.h>
#include <unistd.h>

#include "state_machine.h"

#define UNUSED(x) (void)(x)

typedef enum {
    ST_INIT = 0,
    ST_IDLE,
    ST_RUNNING,
    ST_FAULT,

    ST_COUNT
} MotorState;

typedef enum {
    EV_READY = 0,
    EV_START,
    EV_TICK,
    EV_STOP,
    EV_FAULT,
    EV_RESET,
} MotorEvent;

typedef struct {
    double speed;
    double target;
    bool isFaulted;
} MotorData;

static void init_enter(void* ctx) {
    printf("Setting up motor.\n");
    MotorData* motor = (MotorData*)ctx;

    motor->isFaulted = false;
    motor->speed = 0.0;
    motor->target = 0.0;
}

static void idle_action(void* ctx) {
    UNUSED(ctx);
    printf("Motor is idling...\n");
}

static void running_enter(void* ctx) {
    MotorData* motor = (MotorData*)ctx;

    printf("Ramping motor up from %.2fRPM to %.2fRPM\n", motor->speed,
           motor->target);

    motor->speed = motor->target;
    printf("Ramp complete: speed = %.2fRPM\n", motor->speed);
}

static void running_action(void* ctx) {
    MotorData* motor = (MotorData*)ctx;

    if (motor->speed != motor->target) {
        printf("Updating speed to %.2fRPM from %.2fRPM\n", motor->target,
               motor->speed);
        motor->speed = motor->target;
    }

    printf("Speed = %.2fRPM\n", motor->speed);
}

static void running_exit(void* ctx) {
    MotorData* motor = (MotorData*)ctx;

    printf("Ramping motor down from %.2fRPM to 0.00RPM\n", motor->speed);

    motor->speed = 0.0;
    motor->target = 0.0;
    printf("Ramp complete: speed = %.2fRPM\n", motor->speed);
}

static void fault_enter(void* ctx) {
    MotorData* motor = (MotorData*)ctx;
    motor->isFaulted = true;

    printf("Motor is faulted.\n");
}

static void fault_exit(void* ctx) {
    MotorData* motor = (MotorData*)ctx;
    motor->isFaulted = false;

    printf("Motor is no longer faulted\n");
}

static StateCallbacks states[ST_COUNT] = {
    [ST_INIT] = {.on_enter = init_enter},
    [ST_IDLE] = {.action = idle_action},
    [ST_RUNNING] = {.on_enter = running_enter,
                    .action = running_action,
                    .on_exit = running_exit},
    [ST_FAULT] = {.on_enter = fault_enter, .on_exit = fault_exit}};

static StateTransition transitions[] = {
    {ST_INIT, EV_READY, ST_IDLE},    {ST_INIT, EV_FAULT, ST_FAULT},

    {ST_IDLE, EV_START, ST_RUNNING}, {ST_IDLE, EV_FAULT, ST_FAULT},

    {ST_RUNNING, EV_STOP, ST_IDLE},  {ST_RUNNING, EV_FAULT, ST_FAULT},

    {ST_FAULT, EV_RESET, ST_INIT}};

int main(void) {
    MotorData motor;
    StateMachine machine;

    state_machine_init(&machine, ST_INIT, transitions,
                       sizeof(transitions) / sizeof(transitions[0]), states,
                       ST_COUNT, &motor);

    sleep(1);
    state_machine_step(&machine, EV_READY);

    sleep(1);
    motor.target = 1200.0;
    state_machine_step(&machine, EV_START);

    for (int i = 0; i < 10; ++i) {
        sleep(1);
        motor.target += 100.0;
        state_machine_step(&machine, EV_TICK);
    }

    sleep(1);
    state_machine_step(&machine, EV_STOP);

    sleep(1);
    state_machine_step(&machine, EV_FAULT);

    sleep(1);
    state_machine_step(&machine, EV_RESET);

    sleep(1);
    state_machine_step(&machine, EV_READY);

    sleep(1);
    motor.target = -900.0;
    state_machine_step(&machine, EV_START);

    for (int i = 0; i < 5; ++i) {
        sleep(1);
        motor.target += 100.0;
        state_machine_step(&machine, EV_TICK);
    }

    sleep(1);
    state_machine_step(&machine, EV_FAULT);

    for (int i = 0; i < 5; ++i) {
        sleep(1);
        state_machine_step(&machine, EV_TICK);
    }

    sleep(1);
    state_machine_step(&machine, EV_RESET);

    sleep(1);
    state_machine_step(&machine, EV_READY);

    return 0;
}
