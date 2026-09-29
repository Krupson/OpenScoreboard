#pragma once
#include <Arduino.h>
#include <lvgl.h>
#include <functional>

class ScoreboardUI {
public:
    enum class Team : uint8_t { Left = 0, Right = 1 };
    enum class Screen : uint8_t { None, Connecting, Menu, Game, Charging };

    using TeamCallback = std::function<void(Team team)>;
    using Callback     = std::function<void()>;

    void setOnPlus(TeamCallback cb)   { onPlus_ = cb; }
    void setOnMinus(TeamCallback cb)  { onMinus_ = cb; }
    void setOnSwapSides(Callback cb)  { onSwap_ = cb; }
    void setOnResetScore(Callback cb) { onReset_ = cb; }
    void setOnStartGame(Callback cb)  { onStart_ = cb; }

    void begin();

    void showConnecting();
    void showMenu();
    void showGame(bool editMode = false);
    void showCharging();
    Screen currentScreen() const { return screen_; }

    void setEditMode(bool on);
    bool editMode() const { return edit_; }
    void setScore(uint16_t left, uint16_t right);
    void setTeamColors(uint32_t leftHex, uint32_t rightHex);
    void setTeamColors(lv_color_t left, lv_color_t right);

    void setBattery(uint8_t percent, bool charging);
    void setConnection(bool connected, uint8_t bars = 4);

    void showLoading(const char *title = "Sending command...",
                     const char *subtitle = "Waiting for the scoreboard to confirm");
    void hideLoading();
    bool loadingVisible() const;

    void showPowerOff(uint8_t progressPercent, uint32_t remainingMs);
    void hidePowerOff();
    bool powerOffVisible() const;

private:
    TeamCallback onPlus_, onMinus_;
    Callback onSwap_, onReset_, onStart_;

    Screen screen_ = Screen::None;
    bool edit_ = false;
    uint16_t score_[2] = {0, 0};
    lv_color_t color_[2];
    uint8_t battery_ = 100;
    bool charging_ = false;
    bool connected_ = false;
    uint8_t bars_ = 0;

    lv_obj_t *status_ = nullptr;
    lv_obj_t *linkOk_ = nullptr, *bar_[4] = {};
    lv_obj_t *linkOff_ = nullptr;
    lv_obj_t *battBolt_ = nullptr, *battPct_ = nullptr, *battFill_ = nullptr;

    lv_obj_t *loading_ = nullptr, *loadingTitle_ = nullptr, *loadingSub_ = nullptr;
    lv_obj_t *power_ = nullptr, *powerBar_ = nullptr, *powerLeft_ = nullptr;

    struct {
        lv_obj_t *plus[2], *minus[2], *minusIcon[2], *score[2], *hint;
    } game_ = {};
    struct {
        lv_obj_t *pill[2], *score[2];
    } menu_ = {};
    struct {
        lv_obj_t *block[5], *pct, *blinkObj;
        lv_timer_t *blinkTimer;
        bool blinkOn;
    } charge_ = {};

    void buildStatusBar();
    void buildLoadingOverlay();
    void buildPowerOverlay();
    lv_obj_t *buildConnecting();
    lv_obj_t *buildMenu();
    lv_obj_t *buildGame();
    lv_obj_t *buildCharging();

    void loadScreen(lv_obj_t *scr, Screen id, bool statusBar);
    void resetScreenWidgets();

    void applyScore();
    void applyColors();
    void applyEditVisibility();
    void applyBattery();
    void applyConnection();

    lv_obj_t *menuButton(lv_obj_t *parent, const char *symbol, const char *label, uint8_t action);

    static void scoreButtonEvent(lv_event_t *e);
    static void menuButtonEvent(lv_event_t *e);
    static void blinkTimerCb(lv_timer_t *t);
};
