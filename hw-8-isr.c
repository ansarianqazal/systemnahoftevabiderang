/*
 * جلسه هشتم: نمونه آموزشی ISR برای رویدادهای حساس به زمان
 * این کد شبه‌کد C و مستقل از سخت‌افزار است، نه درایور دستگاه واقعی.
 * ISR فقط رویداد را ثبت می‌کند؛ پردازش اصلی در حلقه کنترل انجام می‌شود.
 */
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    EVENT_NONE = 0,
    EVENT_EMERGENCY_STOP = 1u << 0,
    EVENT_WATER_SAMPLE = 1u << 1,
    EVENT_DOOR_CHANGE = 1u << 2
} EventFlag;

/* در کد واقعی، دسترسی اتمیک و پاک‌کردن پرچم‌ها باید متناسب با MCU باشد. */
static volatile uint32_t pending_events = EVENT_NONE;
static volatile uint16_t water_sample = 0;
static volatile bool door_state_changed = false;

/* نام و امضای ISR وابسته به جدول بردار و toolchain هدف است. */
void emergency_button_isr(void)
{
    pending_events |= EVENT_EMERGENCY_STOP;
    /* از تأخیر، چاپ، انتظار و منطق سنگین داخل ISR خودداری می‌شود. */
}

void water_sensor_isr(uint16_t sampled_value)
{
    water_sample = sampled_value;
    pending_events |= EVENT_WATER_SAMPLE;
}

void door_sensor_isr(void)
{
    door_state_changed = true;
    pending_events |= EVENT_DOOR_CHANGE;
}

/* این تابع در حلقه اصلی/Task اجرا می‌شود، نه داخل ISR. */
static void process_events(void)
{
    uint32_t events = pending_events;
    pending_events = EVENT_NONE;

    if ((events & EVENT_EMERGENCY_STOP) != 0u) {
        /* منطق سطح بالای توقف ایمن در این بخش رسیدگی می‌شود. */
    }

    if ((events & EVENT_WATER_SAMPLE) != 0u) {
        uint16_t level = water_sample;
        (void)level; /* TODO: بررسی محدوده و به‌روزرسانی FSM */
    }

    if ((events & EVENT_DOOR_CHANGE) != 0u) {
        bool changed = door_state_changed;
        door_state_changed = false;
        (void)changed; /* TODO: بررسی وضعیت درب و اجازه ادامه چرخه */
    }
}

int main(void)
{
    for (;;) {
        process_events();
        /* TODO: اجرای یک گام از FSM و سایر کارهای دوره‌ای */
    }
    return 0;
}
