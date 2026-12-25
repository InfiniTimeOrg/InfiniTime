#pragma once

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>

#include <FreeRTOS.h>

#include "drivers/Bma421.h"
#include "components/ble/MotionService.h"
#include "utility/CircularBuffer.h"

namespace Pinetime {
  namespace Controllers {
    class FS;

    class MotionController {
    public:
      enum class DeviceTypes {
        Unknown,
        BMA421,
        BMA425,
      };

      enum class Days : uint8_t {
        Today = 0,
        Yesterday,
      };

      static constexpr uint8_t stepHistorySize = 7; // Number of days, including today

      void LoadSteps(FS& fs);
      void SaveSteps(FS& fs);

      // Returns whether another day has started, the sensor has to count from 0 then
      bool SetDate(std::chrono::sys_days date);

      // sensorSteps: steps counted by the sensor since it was reset
      void Update(int16_t x, int16_t y, int16_t z, uint32_t sensorSteps);

      int16_t X() const {
        return xHistory[0];
      }

      int16_t Y() const {
        return yHistory[0];
      }

      int16_t Z() const {
        return zHistory[0];
      }

      uint32_t NbSteps(Days day = Days::Today) const {
        return NbSteps(static_cast<uint8_t>(day));
      }

      uint32_t NbSteps(uint8_t daysAgo) const;

      void ResetTrip() {
        currentTripSteps = 0;
      }

      uint32_t GetTripSteps() const {
        return currentTripSteps;
      }

      bool ShouldRaiseWake() const;
      bool ShouldLowerSleep() const;

      int32_t CurrentShakeSpeed() const {
        return accumulatedSpeed;
      }

      DeviceTypes DeviceType() const {
        return deviceType;
      }

      void Init(Pinetime::Drivers::Bma421::DeviceTypes types);

      void SetService(Pinetime::Controllers::MotionService* service) {
        this->service = service;
      }

      Pinetime::Controllers::MotionService* GetService() const {
        return service;
      }

    private:
      // SystemTask counts the steps while DisplayApp shows and saves them.
      // A day fits in one word, so it is never read half updated
      struct DaySteps {
        uint32_t date : 14; // Days since firstDate
        uint32_t steps : 18;
      };

      static constexpr std::chrono::sys_days firstDate = std::chrono::year {2020} / 1 / 1;
      static constexpr int nbDates = 1 << 14;
      static constexpr uint32_t maxSteps = (1 << 18) - 1;

      struct StepHistory {
        static constexpr uint32_t currentVersion = 1;
        uint32_t version = currentVersion;
        // Today comes first. The others are in no particular order: they are looked up by date,
        // so that setting the clock doesn't mix them up
        std::array<DaySteps, stepHistorySize> days {};
      };

      StepHistory stepHistory;
      std::atomic<bool> stepsChanged {false}; // Since they were saved
      uint32_t stepsBeforeReset = 0;          // Steps of today that the sensor doesn't know about
      uint32_t currentTripSteps = 0;

      bool isDateSet = false; // The clock starts in 1970 when the battery ran out
      uint16_t lastKnownDate = 0;

      TickType_t lastTime = 0;
      TickType_t time = 0;

      struct AccelStats {
        static constexpr uint8_t numHistory = 2;

        int16_t xMean = 0;
        int16_t yMean = 0;
        int16_t zMean = 0;
        int16_t prevXMean = 0;
        int16_t prevYMean = 0;
        int16_t prevZMean = 0;

        uint32_t xVariance = 0;
        uint32_t yVariance = 0;
        uint32_t zVariance = 0;
      };

      AccelStats GetAccelStats() const;

      AccelStats stats = {};

      static constexpr uint8_t histSize = 8;
      Utility::CircularBuffer<int16_t, histSize> xHistory = {};
      Utility::CircularBuffer<int16_t, histSize> yHistory = {};
      Utility::CircularBuffer<int16_t, histSize> zHistory = {};
      int32_t accumulatedSpeed = 0;

      DeviceTypes deviceType = DeviceTypes::Unknown;
      Pinetime::Controllers::MotionService* service = nullptr;
    };
  }
}
