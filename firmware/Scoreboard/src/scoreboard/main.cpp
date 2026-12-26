#include <Arduino.h>
#include <Config.h>
#include <OneButton.h>
#include <WiFi.h>
#include <NetworkClient.h>
#include <WiFiAP.h>
#include <ESPmDNS.h>
#include <common/scoreboard/scoreboard.h>

const char *ssid = WIFI_SSID;
const char *password = WIFI_PASSWORD;

bool isServerStarted = false;

Scoreboard scoreboard;
OneButton team1AddButton;
OneButton team1SubButton;
OneButton team2AddButton;
OneButton team2SubButton;
OneButton resetScoreButton;
OneButton switchSidesButton;
OneButton configButton;

NetworkServer server(SERVER_PORT);

enum ScoreboardCommand { CMD_T1_ADD, CMD_T2_ADD };
static QueueHandle_t scoreboardQueue;

void setupServer();
void handleServer();
void scoreboardTask(void *param);
void serverTask(void *param);

void setup() {
    pinMode(WIFI_ENABLE, OUTPUT);
    digitalWrite(WIFI_ENABLE, LOW);
    delay(100);
    pinMode(WIFI_ANT_CONFIG, OUTPUT);
    digitalWrite(WIFI_ANT_CONFIG, HIGH);

    pinMode(PIN_BUZZER, OUTPUT);
    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, HIGH);

    team1AddButton.setup(PIN_T1_ADD, INPUT_PULLUP, true);
    team1SubButton.setup(PIN_T1_SUB, INPUT_PULLUP, true);
    team2AddButton.setup(PIN_T2_ADD, INPUT_PULLUP, true);
    team2SubButton.setup(PIN_T2_SUB, INPUT_PULLUP, true);
    resetScoreButton.setup(PIN_RESET_SCORE, INPUT_PULLUP, true);
    switchSidesButton.setup(PIN_SWITCH_SIDES, INPUT_PULLUP, true);
    configButton.setup(PIN_CONFIG, INPUT_PULLUP, true);

    team1AddButton.attachClick([]() { scoreboard.onT1Add(); });
    team1SubButton.attachClick([]() { scoreboard.onT1Sub(); });
    team2AddButton.attachClick([]() { scoreboard.onT2Add(); });
    team2SubButton.attachClick([]() { scoreboard.onT2Sub(); });
    configButton.attachClick([]() {
        if (!isServerStarted) {
            isServerStarted = true;
            setupServer(); // FIXME: Locking main thread!
            scoreboard.beep(Scoreboard::LONG);
        }
    });

    switchSidesButton.attachLongPressStart([]() {scoreboard.onSwitchSides();});
    resetScoreButton.attachLongPressStart([]() {scoreboard.onResetScore();});
    configButton.attachLongPressStart([]() {scoreboard.onConfigToggle();});

    team1AddButton.attachLongPressStart([]() { scoreboard.onBrightnessUp(); });
    team1AddButton.attachDuringLongPress([]() { scoreboard.onBrightnessUp(); });
    team1AddButton.attachLongPressStop([]() { scoreboard.onBrightnessSave(); });
    team1SubButton.attachLongPressStart([]() { scoreboard.onBrightnessDown(); });
    team1SubButton.attachDuringLongPress([]() { scoreboard.onBrightnessDown(); });
    team1SubButton.attachLongPressStop([]() { scoreboard.onBrightnessSave(); });

    scoreboard.begin();

    scoreboardQueue = xQueueCreate(10, sizeof(ScoreboardCommand));

    xTaskCreate(scoreboardTask, "scoreboard", 4096, nullptr, 1, nullptr);
    xTaskCreate(serverTask, "server", 8192, nullptr, 1, nullptr);
}

void loop() {
    vTaskDelete(nullptr);
}

void scoreboardTask(void *param) {
    while (true) {
        ScoreboardCommand cmd;
        while (xQueueReceive(scoreboardQueue, &cmd, 0) == pdTRUE) {
            switch (cmd) {
                case CMD_T1_ADD: scoreboard.onT1Add(); break;
                case CMD_T2_ADD: scoreboard.onT2Add(); break;
            }
        }

        team1AddButton.tick();
        team1SubButton.tick();
        team2AddButton.tick();
        team2SubButton.tick();
        resetScoreButton.tick();
        switchSidesButton.tick();
        configButton.tick();

        scoreboard.tick();

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void serverTask(void *param) {
    while (true) {
        handleServer();
        taskYIELD();
    }
}

void setupServer() {
    delay(1000);

    if (!WiFi.softAP(ssid, password)) {
        while (1);
    }
    IPAddress myIP = WiFi.softAPIP();

    if (!MDNS.begin("scoreboard")) {
        while (1) {
            delay(1000);
        }
    }
    MDNS.addService("_http", "_tcp", SERVER_PORT);

    server.begin();
    digitalWrite(LED_BUILTIN, LOW);
}

void handleServer() {
    if (!isServerStarted) return;

    NetworkClient client = server.accept();

    if (client) {
        String currentLine = "";
        while (client.connected()) {
            if (client.available()) {
                char c = client.read();
                if (c == '\n') {
                    if (currentLine.length() == 0) {
                        client.println("HTTP/1.1 200 OK");
                        client.println("Content-type:text/html");
                        client.println();

                        client.print(R"(<meta name="viewport" content="width=device-width, initial-scale=1.0">)");
                        client.print(
                            R"(<p style="text-align: center;"><a href="/T1" style="font-size: 100px;">T1</a></p>)");
                        client.print(R"(<br><br><br><br>)");
                        client.print(
                            R"(<p style="text-align: center;"><a href="/T2" style="font-size: 100px;">T2</a></p>)");

                        client.println();
                        break;
                    } else {
                        currentLine = "";
                    }
                } else if (c != '\r') {
                    currentLine += c;
                }

                if (currentLine.endsWith("GET /T1")) {
                    ScoreboardCommand cmd = CMD_T1_ADD;
                    xQueueSend(scoreboardQueue, &cmd, 0);
                }
                if (currentLine.endsWith("GET /T2")) {
                    ScoreboardCommand cmd = CMD_T2_ADD;
                    xQueueSend(scoreboardQueue, &cmd, 0);
                }
            }
        }
        client.stop();
    }
}
