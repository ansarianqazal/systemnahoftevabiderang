# جلسه نهم: RTOS، چندوظیفگی و حفاظت از منابع مشترک

## ۱. هدف تمرین
در این مدل، منطق کنترل ماشین لباسشویی به چند Task تقسیم می‌شود. نمونه‌ها آموزشی‌اند و برای شبیه‌سازی/مطالعه هستند؛ به سخت‌افزار واقعی یا موتور، شیر و هیتر متصل نشوند.

## ۲. تقسیم وظایف

| Task | مسئولیت | دوره پیشنهادی در مدل | اولویت نسبی |
|---|---|---:|---|
| SafetyTask | بررسی رویدادهای ایمنی و ثبت inhibit | 10 ms | بسیار بالا |
| SensorTask | نمونه‌برداری فرضی حسگرها | 20 ms | بالا |
| ControlTask | اجرای یک گام FSM | 50 ms | بالا |
| UiTask | دریافت فرمان کاربر و نمایش وضعیت | 100 ms | متوسط |
| LogTask | ثبت رویدادها | 500 ms | پایین |

دوره‌ها و اولویت‌ها صرفاً فرض طراحی‌اند و باید با زمان اجرای اندازه‌گیری‌شده و پلتفرم نهایی بازبینی شوند.

## ۳. نمودار جریان وظایف

```mermaid
flowchart TD
    S[SensorTask: خواندن نمونه‌ها] -->|داده تازه| Q[صف/بافر نمونه‌ها]
    Q --> C[ControlTask: به‌روزرسانی FSM]
    E[SafetyTask: پایش رویدادها] -->|Safety inhibit| C
    U[UiTask: فرمان کاربر] -->|فرمان معتبر| C
    C --> O[لایه خروجی انتزاعی]
    C --> L[LogTask: ثبت وضعیت]
```

## ۴. منبع مشترک و Mutex
فرض می‌کنیم چند Task به ساختار وضعیت مشترک دسترسی دارند. Mutex از دسترسی هم‌زمان ناسازگار به آن ساختار جلوگیری می‌کند. در کد واقعی، قفل باید کوتاه‌مدت باشد و نباید داخل ISR گرفته شود.

نمونه شبه‌کد با API شبیه FreeRTOS:

```c
typedef struct {
    int water_level;
    int washer_state;
    int fault_code;
} SharedStatus;

SharedStatus status;
SemaphoreHandle_t status_mutex;

void SensorTask(void *arg)
{
    for (;;) {
        int sample = read_simulated_water_level();

        if (xSemaphoreTake(status_mutex, pdMS_TO_TICKS(5)) == pdTRUE) {
            status.water_level = sample;
            xSemaphoreGive(status_mutex);
        }

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

void ControlTask(void *arg)
{
    for (;;) {
        SharedStatus snapshot;

        if (xSemaphoreTake(status_mutex, pdMS_TO_TICKS(5)) == pdTRUE) {
            snapshot = status; /* کپی سریع؛ پردازش بیرون از قفل */
            xSemaphoreGive(status_mutex);
            update_fsm_from_snapshot(&snapshot);
        }

        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
```

توابع `read_simulated_water_level` و `update_fsm_from_snapshot`، APIهای نمونه و تعریف‌نشده‌اند؛ برای کامپایل باید با توابع پروژه جایگزین شوند.

## ۵. Race condition و Deadlock
- **Race condition:** نتیجه به ترتیب زمان‌بندی Taskها وابسته شود؛ برای نمونه، ControlTask داده را هم‌زمان با نوشتن SensorTask بخواند.
- **Deadlock:** دو Task هرکدام قفلی را نگه دارند و منتظر قفل دیگری بمانند.
- کاهش ریسک: ترتیب ثابت گرفتن قفل‌ها، زمان نگهداری کوتاه، پرهیز از انتظار طولانی داخل قفل و تعیین timeout.

## ۶. نتیجه‌گیری
تقسیم کار به Taskها مسئولیت‌ها را روشن می‌کند. Mutex از داده مشترک محافظت می‌کند، اما برای رویدادهای کوتاه و ارسال داده بین Taskها ممکن است صف یا سازوکار اتمیک مناسب‌تر باشد. رفتار واقعی زمان‌بندی باید با RTOS و سخت‌افزار هدف آزمایش شود.
