#include "components/motion/MotionController.h"

#include <algorithm>
#include <cstdlib>
#include <utility>

#include <task.h>

#include "components/fs/FS.h"
#include "utility/Math.h"

using namespace Pinetime::Controllers;

namespace {
  constexpr inline int32_t Clamp(int32_t val, int32_t min, int32_t max) {
    return val < min ? min : (val > max ? max : val);
  }

  // only returns meaningful values if inputs are acceleration due to gravity
  int16_t DegreesRolled(int16_t y, int16_t z, int16_t prevY, int16_t prevZ) {
    int16_t prevYAngle = Pinetime::Utility::Asin(Clamp(prevY * 32, -32767, 32767));
    int16_t yAngle = Pinetime::Utility::Asin(Clamp(y * 32, -32767, 32767));

    if (z < 0 && prevZ < 0) {
      return yAngle - prevYAngle;
    }
    if (prevZ < 0) {
      if (y < 0) {
        return -prevYAngle - yAngle - 180;
      }
      return -prevYAngle - yAngle + 180;
    }
    if (z < 0) {
      if (y < 0) {
        return prevYAngle + yAngle + 180;
      }
      return prevYAngle + yAngle - 180;
    }
    return prevYAngle - yAngle;
  }

  constexpr const char* stepsFileName = "/.system/steps.dat";
}

void MotionController::LoadSteps(FS& fs) {
  lfs_file_t file;
  if (fs.FileOpen(&file, stepsFileName, LFS_O_RDONLY) != LFS_ERR_OK) {
    return;
  }
  StepHistory history;
  const int size = fs.FileRead(&file, reinterpret_cast<uint8_t*>(&history), sizeof(history));
  fs.FileClose(&file);
  if (size != sizeof(history) || history.version != StepHistory::currentVersion) {
    return;
  }

  stepHistory = history;
  stepsBeforeReset = stepHistory.days[0].steps;
  lastKnownDate = stepHistory.days[0].date;
}

void MotionController::SaveSteps(FS& fs) {
  // Clear it before copying the history: steps counted from now on are saved the next time
  if (!stepsChanged.exchange(false)) {
    return;
  }
  const StepHistory history = stepHistory;

  fs.DirCreate("/.system"); // Does nothing if it exists
  lfs_file_t file;
  if (fs.FileOpen(&file, stepsFileName, LFS_O_WRONLY | LFS_O_CREAT) != LFS_ERR_OK) {
    stepsChanged = true;
    return;
  }
  const int size = fs.FileWrite(&file, reinterpret_cast<const uint8_t*>(&history), sizeof(history));
  if (fs.FileClose(&file) != LFS_ERR_OK || size != sizeof(history)) {
    stepsChanged = true;
  }
}

bool MotionController::SetDate(std::chrono::sys_days date) {
  const bool wasDateSet = std::exchange(isDateSet, date >= firstDate);
  int newDate;
  if (isDateSet) {
    newDate = (date - firstDate).count();
  } else {
    // Go on from the last known day until the clock is set
    newDate = lastKnownDate + (std::max(date, std::chrono::sys_days {}) - std::chrono::sys_days {}).count();
  }
  newDate %= nbDates;

  DaySteps& today = stepHistory.days[0];
  if (newDate == today.date) {
    return false;
  }

  uint32_t steps = 0;
  if (isDateSet && !wasDateSet) {
    // The steps counted since the reboot belong to the day that is known now
    steps = today.steps - stepsBeforeReset;
    today.steps = stepsBeforeReset;
  }

  // Go back to this day if it is known. If not, it replaces a day without steps or else the furthest one:
  // that's the oldest, unless the clock was wrong for a while
  auto priority = [newDate](const DaySteps& day) {
    if (day.date == newDate) {
      return nbDates + 1;
    }
    return day.steps == 0 ? nbDates : std::abs(day.date - newDate);
  };
  DaySteps& day = *std::ranges::max_element(stepHistory.days, {}, priority);
  if (day.date == newDate) {
    steps += day.steps;
  }
  std::swap(today, day);
  stepsBeforeReset = std::min(steps, maxSteps);
  today = {.date = static_cast<uint32_t>(newDate), .steps = stepsBeforeReset};
  stepsChanged = true;

  if (service != nullptr) {
    service->OnNewStepCountValue(NbSteps());
  }
  return true;
}

uint32_t MotionController::NbSteps(uint8_t daysAgo) const {
  const DaySteps today = stepHistory.days[0];
  if (daysAgo == 0) {
    return today.steps;
  }
  for (const DaySteps day : stepHistory.days) {
    if (day.date == today.date - daysAgo) {
      return day.steps;
    }
  }
  return 0;
}

void MotionController::Update(int16_t x, int16_t y, int16_t z, uint32_t sensorSteps) {
  uint32_t oldSteps = NbSteps();
  uint32_t nbSteps = std::min(stepsBeforeReset + sensorSteps, maxSteps);
  if (oldSteps != nbSteps && service != nullptr) {
    service->OnNewStepCountValue(nbSteps);
  }

  if (service != nullptr && (xHistory[0] != x || yHistory[0] != y || zHistory[0] != z)) {
    service->OnNewMotionValues(x, y, z);
  }

  lastTime = time;
  time = xTaskGetTickCount();

  xHistory++;
  xHistory[0] = x;
  yHistory++;
  yHistory[0] = y;
  zHistory++;
  zHistory[0] = z;

  // Update accumulated speed
  // Currently polling at 10Hz, if this ever goes faster scalar and EMA might need adjusting
  TickType_t timeDelta = time - lastTime;
  if (timeDelta > 0) {
    int32_t speed = std::abs(zHistory[0] - zHistory[histSize - 1] + ((yHistory[0] - yHistory[histSize - 1]) / 2) +
                             ((xHistory[0] - xHistory[histSize - 1]) / 4)) *
                    100 / timeDelta;
    // integer version of (.2 * speed) + ((1 - .2) * accumulatedSpeed);
    accumulatedSpeed = speed / 5 + accumulatedSpeed * 4 / 5;
  }

  stats = GetAccelStats();

  int32_t deltaSteps = nbSteps - oldSteps;
  if (deltaSteps > 0) {
    currentTripSteps += deltaSteps;
  }
  if (nbSteps != oldSteps) {
    stepHistory.days[0].steps = nbSteps;
    stepsChanged = true;
  }
}

MotionController::AccelStats MotionController::GetAccelStats() const {
  AccelStats stats;

  for (uint8_t i = 0; i < AccelStats::numHistory; i++) {
    stats.xMean += xHistory[histSize - i];
    stats.yMean += yHistory[histSize - i];
    stats.zMean += zHistory[histSize - i];
    stats.prevXMean += xHistory[1 + i];
    stats.prevYMean += yHistory[1 + i];
    stats.prevZMean += zHistory[1 + i];
  }
  stats.xMean /= AccelStats::numHistory;
  stats.yMean /= AccelStats::numHistory;
  stats.zMean /= AccelStats::numHistory;
  stats.prevXMean /= AccelStats::numHistory;
  stats.prevYMean /= AccelStats::numHistory;
  stats.prevZMean /= AccelStats::numHistory;

  for (uint8_t i = 0; i < AccelStats::numHistory; i++) {
    stats.xVariance += (xHistory[histSize - i] - stats.xMean) * (xHistory[histSize - i] - stats.xMean);
    stats.yVariance += (yHistory[histSize - i] - stats.yMean) * (yHistory[histSize - i] - stats.yMean);
    stats.zVariance += (zHistory[histSize - i] - stats.zMean) * (zHistory[histSize - i] - stats.zMean);
  }
  stats.xVariance /= AccelStats::numHistory;
  stats.yVariance /= AccelStats::numHistory;
  stats.zVariance /= AccelStats::numHistory;

  return stats;
}

bool MotionController::ShouldRaiseWake() const {
  constexpr uint32_t varianceThresh = 56 * 56;
  constexpr int16_t xThresh = 384;
  constexpr int16_t yThresh = -64;
  constexpr int16_t rollDegreesThresh = -45;

  if (std::abs(stats.xMean) > xThresh) {
    return false;
  }

  // if the variance is below the threshold, the accelerometer values can be considered to be from acceleration due to gravity
  if (stats.yVariance > varianceThresh || (stats.yMean < -724 && stats.zVariance > varianceThresh) || stats.yMean > yThresh) {
    return false;
  }

  return DegreesRolled(stats.yMean, stats.zMean, stats.prevYMean, stats.prevZMean) < rollDegreesThresh;
}

bool MotionController::ShouldLowerSleep() const {
  if ((stats.xMean > 887 && DegreesRolled(stats.xMean, stats.zMean, stats.prevXMean, stats.prevZMean) > 30) ||
      (stats.xMean < -887 && DegreesRolled(stats.xMean, stats.zMean, stats.prevXMean, stats.prevZMean) < -30)) {
    return true;
  }

  if (stats.yMean < 724 || DegreesRolled(stats.yMean, stats.zMean, stats.prevYMean, stats.prevZMean) < 30) {
    return false;
  }

  for (uint8_t i = AccelStats::numHistory + 1; i < yHistory.Size(); i++) {
    if (yHistory[i] < 265) {
      return false;
    }
  }

  return true;
}

void MotionController::Init(Pinetime::Drivers::Bma421::DeviceTypes types) {
  switch (types) {
    case Drivers::Bma421::DeviceTypes::BMA421:
      this->deviceType = DeviceTypes::BMA421;
      break;
    case Drivers::Bma421::DeviceTypes::BMA425:
      this->deviceType = DeviceTypes::BMA425;
      break;
    default:
      this->deviceType = DeviceTypes::Unknown;
      break;
  }
}
