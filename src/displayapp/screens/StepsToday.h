#pragma once

#include <cstdint>
#include <lvgl/lvgl.h>
#include "displayapp/screens/Screen.h"
#include <components/motion/MotionController.h>
#include "displayapp/widgets/PageIndicator.h"
#include "utility/DirtyValue.h"

namespace Pinetime {

  namespace Controllers {
    class Settings;
  }

  namespace Applications {
    namespace Screens {

      class StepsToday : public Screen {
      public:
        StepsToday(Controllers::MotionController& motionController, Controllers::Settings& settingsController);
        ~StepsToday() override;

        void Refresh() override;
        void lapBtnEventHandler(lv_event_t event);

      private:
        Controllers::MotionController& motionController;
        Controllers::Settings& settingsController;

        Utility::DirtyValue<uint32_t> currentTripSteps {};
        Utility::DirtyValue<uint32_t> stepsCount {};
        Utility::DirtyValue<uint32_t> stepsGoal {};

        lv_obj_t* lSteps;
        lv_obj_t* lStepsYesterday;
        lv_obj_t* lStepsGoal;
        lv_obj_t* stepsArc;
        lv_obj_t* resetBtn;
        lv_obj_t* resetButtonLabel;
        lv_obj_t* tripLabel;

        Widgets::PageIndicator pageIndicator {0, 2};

        lv_task_t* taskRefresh;
      };
    }
  }
}
