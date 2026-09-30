#include <Arduino.h>
#include <OneButton.h>
#include "ui/watch_ui.h"
#include <Wire.h>
#include <lvgl.h>
#include "pin_config.h"
#include "Arduino_GFX_Library.h"
#include "Arduino_DriveBus_Library.h"
#include "XPowersLib.h"

// Setup UI
static constexpr uint32_t LVGL_BUFFER_LINES = 20;
Arduino_DataBus *bus = new Arduino_ESP32QSPI(LCD_CS, LCD_SCLK, LCD_SDIO0, LCD_SDIO1, LCD_SDIO2, LCD_SDIO3);
Arduino_CO5300 *gfx = new Arduino_CO5300(bus, LCD_RESET, 0, LCD_WIDTH, LCD_HEIGHT, 22, 0, 0, 0);
std::shared_ptr<Arduino_IIC_DriveBus> IIC_Bus = std::make_shared<Arduino_HWIIC>(IIC_SDA, IIC_SCL, &Wire);

void Arduino_IIC_Touch_Interrupt(void);

std::unique_ptr<Arduino_IIC> FT3168(new Arduino_FT3x68(IIC_Bus, FT3168_DEVICE_ADDRESS, DRIVEBUS_DEFAULT_VALUE,TP_INT,
                                                       Arduino_IIC_Touch_Interrupt));
static bool touchReady = false;
static bool lvglReady = false;

void Arduino_IIC_Touch_Interrupt(void) {
    if (FT3168) FT3168->IIC_Interrupt_Flag = true;
}

static uint32_t millisCb(void) { return millis(); }

static void dispFlush(lv_display_t *display, const lv_area_t *area, uint8_t *px) {
    gfx->draw16bitRGBBitmap(area->x1, area->y1, (uint16_t *) px, lv_area_get_width(area), lv_area_get_height(area));
    lv_display_flush_ready(display);
}

static void touchRead(lv_indev_t *indev, lv_indev_data_t *data) {
    LV_UNUSED(indev);
    data->state = LV_INDEV_STATE_RELEASED;
    if (!touchReady || !FT3168->IIC_Interrupt_Flag) return;
    FT3168->IIC_Interrupt_Flag = false;
    data->point.x = FT3168->IIC_Read_Device_Value(FT3168->Arduino_IIC_Touch::Value_Information::TOUCH_COORDINATE_X);
    data->point.y = FT3168->IIC_Read_Device_Value(FT3168->Arduino_IIC_Touch::Value_Information::TOUCH_COORDINATE_Y);
    data->state = LV_INDEV_STATE_PRESSED;
}

static void rounderCb(lv_event_t *e) {
    lv_area_t *a = (lv_area_t *) lv_event_get_param(e);
    int32_t y1 = a->y1 & ~1;
    int32_t y2 = a->y2 | 1;
    a->x1 = 0;
    a->x2 = LCD_WIDTH - 1;
    a->y1 = y1 < 0 ? 0 : y1;
    a->y2 = y2 >= LCD_HEIGHT ? LCD_HEIGHT - 1 : y2;
}

static bool initDisplayAndLvgl() {
    if (!gfx->begin()) return false;
    gfx->fillScreen(RGB565_BLACK);
    gfx->setBrightness(128);

    Wire.begin(IIC_SDA, IIC_SCL);
    for (uint8_t i = 0; i < 5 && !touchReady; i++) {
        touchReady = FT3168->begin();
        if (!touchReady) delay(500);
    }
    if (touchReady)
        FT3168->IIC_Write_Device_State(FT3168->TOUCH_POWER_MODE, FT3168->TOUCH_POWER_MONITOR);

    lv_init();
    lv_tick_set_cb(millisCb);

    size_t bufBytes = (size_t) LCD_WIDTH * LVGL_BUFFER_LINES * 2; // RGB565
    uint8_t *buf = (uint8_t *) heap_caps_malloc(bufBytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (!buf) return false;

    lv_display_t *disp = lv_display_create(LCD_WIDTH, LCD_HEIGHT);
    lv_display_set_color_format(disp, LV_COLOR_FORMAT_RGB565);
    lv_display_set_flush_cb(disp, dispFlush);
    lv_display_set_buffers(disp, buf, nullptr, bufBytes, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_add_event_cb(disp, rounderCb, LV_EVENT_INVALIDATE_AREA, nullptr);

    if (touchReady) {
        lv_indev_t *indev = lv_indev_create();
        lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
        lv_indev_set_read_cb(indev, touchRead);
    }
    return true;
}

// Setup power management
XPowersPMU power;

void adcOn() {
    power.enableTemperatureMeasure();
    // Enable internal ADC detection
    power.enableBattDetection();
    power.enableVbusVoltageMeasure();
    power.enableBattVoltageMeasure();
    power.enableSystemVoltageMeasure();
}

void adcOff() {
    power.disableTemperatureMeasure();
    // Enable internal ADC detection
    power.disableBattDetection();
    power.disableVbusVoltageMeasure();
    power.disableBattVoltageMeasure();
    power.disableSystemVoltageMeasure();
}

enum UiMode : uint8_t { Charging, Normal } uiMode;

struct UiMessage {
    enum Type : uint8_t { SetUiMode, Battery, Connection, Score, Loading, PowerHold, PowerHide, ShowScreen } type;

    union {
        UiMode uiMode;

        struct {
            uint8_t pct;
            bool charging;
        } battery;

        struct {
            uint8_t bars;
        } link;

        struct {
            uint16_t t1, t2;
        } score;

        struct {
            uint8_t progress;
            uint32_t remainingMs;
        } power;

        bool loading;
        uint8_t screen;
    };
};

static QueueHandle_t uiQueue;

void setupUI();

void setupPowerManagement();

void setupServer();

void uiTask(void *param);

void powerManagementTask(void *param);

void serverTask(void *param);

void setup() {
    setupUI();
    setupPowerManagement();
    setupServer();

    uiQueue = xQueueCreate(10, sizeof(UiMessage));

    xTaskCreate(uiTask, "scoreboard", 8192, nullptr, 1, nullptr);
    xTaskCreate(powerManagementTask, "powerManagement", 2048, nullptr, 1, nullptr);
    xTaskCreate(serverTask, "server", 8192, nullptr, 1, nullptr);
}

void loop() {
    vTaskDelete(nullptr);
}

void setupUI() {
    lvglReady = initDisplayAndLvgl();
    if (!lvglReady) {
        while (true) {
            delay(1000);
        }
    }
}

void setupPowerManagement() {
    if (!power.begin(Wire, AXP2101_SLAVE_ADDRESS, IIC_SDA, IIC_SCL)) {
        while (true) {
            delay(1000);
        }
    }
    power.disableIRQ(XPOWERS_AXP2101_ALL_IRQ);
    power.setChargeTargetVoltage(3);
    // Clear all interrupt flags
    power.clearIrqStatus();
    // Enable the required interrupt function
    power.enableIRQ(
        XPOWERS_AXP2101_PKEY_SHORT_IRQ //POWER KEY
    );
    adcOn();

    power.setPowerKeyPressOnTime(XPOWERS_POWERON_512MS);
    power.setPowerKeyPressOffTime(XPOWERS_POWEROFF_4S);
}

void setupServer() {
}

int score[] = {21, 37};
uint32_t t1color = 0x2FD06A;
uint32_t t2color = 0xFF4D4F;
WatchUI ui;
OneButton bootButton;

void uiTask(void *param) {
    ui.begin();

    ui.setTeamColors(t1color, t2color);

    ui.setOnPlus([](WatchUI::Team team) {
        score[(int) team]++;
        UiMessage message{};
        message.type = UiMessage::Score;
        message.score.t1 = score[0];
        message.score.t2 = score[1];
        xQueueSend(uiQueue, &message, 0);
    });
    ui.setOnMinus([](WatchUI::Team team) {
        if (score[(int) team] > 0) {
            score[(int) team]--;
        }
        UiMessage message{};
        message.type = UiMessage::Score;
        message.score.t1 = score[0];
        message.score.t2 = score[1];
        xQueueSend(uiQueue, &message, 0);
    });
    ui.setOnSwapSides([]() {
        uint32_t tempColor = t1color;
        t1color = t2color;
        t2color = tempColor;
        ui.setTeamColors(t1color, t2color);
    });
    ui.setOnResetScore([]() {
        score[0] = 0;
        score[1] = 0;
        UiMessage message{};
        message.type = UiMessage::Score;
        message.score.t1 = score[0];
        message.score.t2 = score[1];
        xQueueSend(uiQueue, &message, 0);
    });
    ui.setOnStartGame([]() {
        ui.showGame();
    });


    bootButton.setup(9, INPUT, true);
    bootButton.attachPress([]() {
        ui.setEditMode(true);
    });
    bootButton.attachIdle([]() {
        ui.setEditMode(false);
    });
    bootButton.setIdleMs(10);


    // bool isCharging = !power.isDischarge();
    // ui.setBattery(power.getBatteryPercent(), isCharging);

    /*if (isCharging) {
        ui.showCharging();
    } else {
        ui.setConnection(true, 3);
        ui.showMenu();
        ui.setScore(score[0], score[1]);
    }*/

    /*ui.setConnection(true, 3);
    ui.showMenu();
    ui.setScore(score[0], score[1]);*/

    unsigned long lastBatteryRead = 0;
    unsigned long lastChargingCheck = 0;
    unsigned long lastUIRender = 0;
    while (true) {
        if (!lvglReady) {
            delay(1000);
            return;
        }

        bootButton.tick();

        UiMessage message;
        while (xQueueReceive(uiQueue, &message, 0) == pdTRUE) {
            switch (message.type) {
                case UiMessage::SetUiMode:
                    switch (message.uiMode) {
                        case Charging:
                            ui.showCharging();
                            break;
                        case Normal:
                            ui.showConnecting();
                            break;
                    }
                    break;
                case UiMessage::Battery:
                    ui.setBattery(message.battery.pct, message.battery.charging);
                    break;
                case UiMessage::Connection:
                    ui.setConnection(message.link.bars > 0, message.link.bars);
                    break;
                case UiMessage::Score:
                    ui.setScore(message.score.t1, message.score.t2);
                    break;
                case UiMessage::Loading:
                    message.loading ? ui.showLoading() : ui.hideLoading();
                    break;
                case UiMessage::PowerHold:
                    ui.showPowerOff(message.power.progress, message.power.remainingMs);
                    break;
                case UiMessage::PowerHide:
                    ui.hidePowerOff();
                    break;
                case UiMessage::ShowScreen:
                    /* switch on message.screen */
                    break;
            }
        }

        /*if (now - lastBatteryRead > 10000) {
            ui.setBattery(power.getBatteryPercent(), !power.isDischarge());
            lastBatteryRead = now;
        }*/

        /*if (now - lastChargingCheck > 500) {
            ui.setBattery(power.getBatteryPercent(), !power.isDischarge());
            lastChargingCheck = now;
        }*/

        lv_timer_handler();
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void powerManagementTask(void *param) {
    UiMessage uiModeMsg{};
    uiModeMsg.type = UiMessage::SetUiMode;
    if (!power.isDischarge()) {
    //if (power.getPowerOnSource() == XPOWER_POWERON_SRC_VBUS_INSERT) { // not working?
        //uiModeMsg.uiMode = Charging;
        uiModeMsg.uiMode = Normal;
    } else {
        uiModeMsg.uiMode = Normal;
    }
    xQueueSend(uiQueue, &uiModeMsg, 0);

    while (true) {
        UiMessage message{};
        message.type = UiMessage::Battery;
        message.battery.pct = power.getBatteryPercent();
        message.battery.charging = !power.isDischarge();
        xQueueSend(uiQueue, &message, 0);

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

void serverTask(void *param) {
    while (true) {
        // do nothing
        taskYIELD();
    }
}
