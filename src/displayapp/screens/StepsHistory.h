#pragma once

#include <array>
#include <cstdint>
#include <lvgl/lvgl.h>
#include "components/datetime/DateTimeController.h"
#include "components/motion/MotionController.h"
#include "displayapp/screens/Screen.h"
#include "displayapp/widgets/PageIndicator.h"
#include "utility/DirtyValue.h"

namespace Pinetime {
  namespace Controllers {
    class Settings;
  }

  namespace Applications {
    namespace Screens {
      class StepsHistory : public Screen {
      public:
        StepsHistory(const Controllers::MotionController& motionController,
                     const Controllers::Settings& settingsController,
                     const Controllers::DateTime& dateTimeController);
        ~StepsHistory() override;

        void Refresh() override;

      private:
        static constexpr uint8_t nbDays = Controllers::MotionController::stepHistorySize;

        const Controllers::MotionController& motionController;
        const Controllers::Settings& settingsController;
        const Controllers::DateTime& dateTimeController;

        Utility::DirtyValue<uint32_t> stepsToday {};
        Utility::DirtyValue<Controllers::DateTime::Days> dayOfWeek {};

        // From today to the oldest day
        std::array<lv_obj_t*, nbDays> bars;
        lv_obj_t* dayLabels;
        lv_obj_t* stepsLabels;

        Widgets::PageIndicator pageIndicator {1, 2};

        lv_task_t* taskRefresh;
      };
    }
  }
}
