#pragma once

#include <pthread.h>
#include "boards/board.h"
#include "fan_controller.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "esp_timer.h"


template <class T>
class LockGuard {
public:
    LockGuard(T& obj) : m_obj(obj) { m_obj.lock(); }
    ~LockGuard() { m_obj.unlock(); }
private:
    T& m_obj;
};

class PowerManagementTask {
  protected:
    pthread_mutex_t m_loop_mutex = PTHREAD_MUTEX_INITIALIZER;
    pthread_cond_t m_loop_cond = PTHREAD_COND_INITIALIZER;

    SemaphoreHandle_t m_mutex;
    TimerHandle_t m_timer;

    char m_logBuffer[256]{};
    float m_chipTempMax = 0;
    float m_vrTemp = 0;
    float m_vrTempInt = 0;
    float m_voltage = 0;
    float m_power = 0;
    float m_current = 0;
    bool m_shutdown = false;
    FanController m_fanController;

    // sleep mode: ASICs off after the chip temp reaches the limit (or on request);
    // fan runs for SLEEP_COOLDOWN_US, then off. Only a restart brings mining back.
  public:
    enum class SleepPhase : uint8_t { Awake = 0, Cooling, Asleep };
    enum class SleepReason : uint8_t { None = 0, Temperature, Request };
  protected:
    volatile SleepPhase m_sleepPhase = SleepPhase::Awake;
    volatile SleepReason m_sleepReason = SleepReason::None;
    volatile bool m_sleepRequested = false;
    int64_t m_sleepStart_us = 0;
    float m_sleepTriggerTemp = 0;
    void enterSleep(SleepReason reason);
    bool handleSleep();  // true while asleep: skip normal fan control
    Board* m_board = nullptr;

    void checkCoreVoltageChanged();
    void checkAsicFrequencyChanged();
    void checkVrFrequencyChanged();
    void readAndPublishPowerTelemetry();
    void applyAsicSettings();
    void task();

    bool startTimer();
    void trigger();

    void logChipTemps();
    void requestChipTemps();

  public:
    PowerManagementTask();

    // synchronized rebooting to now mess up i2c comms
    void restart();

    // sleep mode
    void requestSleep() { m_sleepRequested = true; }
    SleepPhase getSleepPhase() { return m_sleepPhase; }
    SleepReason getSleepReason() { return m_sleepReason; }
    float getSleepTriggerTemp() { return m_sleepTriggerTemp; }
    // seconds since the miner went to sleep (0 when awake)
    uint32_t getSleepSeconds();
    static const char *sleepPhaseName(SleepPhase p);
    static const char *sleepReasonName(SleepReason r);

    static void taskWrapper(void *pvParameters);
    static void create_job_timer(TimerHandle_t xTimer);

    float getPower()
    {
        return m_power;
    };
    float getVoltage()
    {
        return m_voltage;
    };
    float getCurrent()
    {
        return m_current;
    };
    float getChipTempMax()
    {
        return m_chipTempMax;
    };
    float getVRTemp()
    {
        return m_vrTemp;
    };
    float getVRTempInt()
    {
        return m_vrTempInt;
    }

    uint16_t getFanRPM(int channel);

    uint16_t getFanPerc(int ch = 0)
    {
        return m_fanController.getSpeedPerc(ch);
    };

    FanController& getFanController()
    {
        return m_fanController;
    }

    void lock() {
        xSemaphoreTakeRecursive(m_mutex, portMAX_DELAY);
    }

    void unlock() {
        xSemaphoreGiveRecursive(m_mutex);
    }

    void shutdown();

    bool isShutdown() {
        return m_shutdown;
    }
};
