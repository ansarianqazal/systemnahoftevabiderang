/*
 * جلسه پنجم: ساختار اولیه منطق FSM ماشین لباسشویی هوشمند
 * کد آموزشی و مستقل از سخت‌افزار است؛ برای کنترل مستقیم دستگاه واقعی نیست.
 */
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    ST_IDLE,
    ST_CHECKING_LOAD,
    ST_LOCKING_DOOR,
    ST_FILLING,
    ST_WASHING,
    ST_DRAINING,
    ST_RINSING,
    ST_FINAL_DRAIN,
    ST_SPINNING,
    ST_COMPLETE,
    ST_ERROR
} WasherState;

typedef struct {
    bool start_requested;
    bool door_closed;
    bool door_locked;
    bool load_valid;
    bool water_level_reached;
    bool drain_complete;
    bool wash_time_elapsed;
    bool rinse_time_elapsed;
    bool spin_time_elapsed;
    bool safety_fault;
} WasherInputs;

typedef struct {
    bool request_door_lock;
    bool request_inlet_open;
    bool request_wash;
    bool request_drain;
    bool request_spin;
    bool alarm;
    bool cycle_complete;
} WasherOutputs;

typedef struct {
    WasherState state;
    WasherOutputs outputs;
} WasherController;

static void clear_outputs(WasherOutputs *out)
{
    out->request_door_lock = false;
    out->request_inlet_open = false;
    out->request_wash = false;
    out->request_drain = false;
    out->request_spin = false;
    out->alarm = false;
    out->cycle_complete = false;
}

static void enter_error(WasherController *ctl)
{
    ctl->state = ST_ERROR;
    clear_outputs(&ctl->outputs);
    ctl->outputs.alarm = true;
}

/* یک گام منطقی FSM؛ ورودی‌ها در این نمونه از شبیه‌ساز/لایه انتزاعی می‌آیند. */
static void washer_step(WasherController *ctl, const WasherInputs *in)
{
    clear_outputs(&ctl->outputs);

    /* خطای ایمنی بر منطق عادی اولویت دارد. */
    if (in->safety_fault) {
        enter_error(ctl);
        return;
    }

    switch (ctl->state) {
    case ST_IDLE:
        if (in->start_requested)
            ctl->state = ST_CHECKING_LOAD;
        break;

    case ST_CHECKING_LOAD:
        if (in->load_valid)
            ctl->state = ST_LOCKING_DOOR;
        else
            enter_error(ctl);
        break;

    case ST_LOCKING_DOOR:
        ctl->outputs.request_door_lock = true;
        if (in->door_closed && in->door_locked)
            ctl->state = ST_FILLING;
        break;

    case ST_FILLING:
        ctl->outputs.request_inlet_open = true;
        if (in->water_level_reached)
            ctl->state = ST_WASHING;
        break;

    case ST_WASHING:
        ctl->outputs.request_wash = true;
        if (in->wash_time_elapsed)
            ctl->state = ST_DRAINING;
        break;

    case ST_DRAINING:
        ctl->outputs.request_drain = true;
        if (in->drain_complete)
            ctl->state = ST_RINSING;
        break;

    case ST_RINSING:
        ctl->outputs.request_inlet_open = true;
        if (in->rinse_time_elapsed)
            ctl->state = ST_FINAL_DRAIN;
        break;

    case ST_FINAL_DRAIN:
        ctl->outputs.request_drain = true;
        if (in->drain_complete)
            ctl->state = ST_SPINNING;
        break;

    case ST_SPINNING:
        ctl->outputs.request_spin = true;
        if (in->spin_time_elapsed)
            ctl->state = ST_COMPLETE;
        break;

    case ST_COMPLETE:
        ctl->outputs.cycle_complete = true;
        break;

    case ST_ERROR:
    default:
        ctl->outputs.alarm = true;
        break;
    }
}

int main(void)
{
    WasherController controller = { .state = ST_IDLE, .outputs = {0} };
    WasherInputs inputs = {0};

    /* در نسخه اجرایی، این حلقه با زمان‌بند و درایورهای پلتفرم جایگزین می‌شود. */
    for (;;) {
        /* TODO: دریافت ورودی‌های نمونه‌برداری‌شده از لایه سخت‌افزار */
        washer_step(&controller, &inputs);
        /* TODO: اعمال درخواست‌های خروجی از طریق لایه انتزاعی ایمن */
    }

    return 0;
}
