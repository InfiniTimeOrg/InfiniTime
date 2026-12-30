#pragma once

#include <cstdint>
#include <memory>
#include <lvgl/lvgl.h>
#include "displayapp/screens/Screen.h"
#include "displayapp/screens/ScreenList.h"
#include "displayapp/screens/StepsHistory.h"
#include <components/motion/MotionController.h>
#include "displayapp/apps/Apps.h"
#include "displayapp/Controllers.h"
#include "displayapp/widgets/PageIndicator.h"
#include "Symbols.h"
#include "utility/DirtyValue.h"

namespace Pinetime {

  namespace Controllers {
    class Settings;
  }

  namespace Applications {
    namespace Screens {

      class Steps : public Screen {
      public:
        Steps(Controllers::MotionController& motionController, Controllers::Settings& settingsController);
        ~Steps() override;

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

    template <>
    struct AppTraits<Apps::Steps> {
      static constexpr Apps app = Apps::Steps;
      static constexpr const char* icon = Screens::Symbols::shoe;

      static Screens::Screen* Create(AppControllers& controllers) {
        return new Screens::ScreenList<2>(controllers.displayApp,
                                          0,
                                          {[&controllers]() -> std::unique_ptr<Screens::Screen> {
                                             return std::make_unique<Screens::Steps>(controllers.motionController,
                                                                                     controllers.settingsController);
                                           },
                                           [&controllers]() -> std::unique_ptr<Screens::Screen> {
                                             return std::make_unique<Screens::StepsHistory>(controllers.motionController,
                                                                                            controllers.settingsController,
                                                                                            controllers.dateTimeController);
                                           }},
                                          Screens::ScreenListModes::UpDown);
      };

      static bool IsAvailable(Pinetime::Controllers::FS& /*filesystem*/) {
        return true;
      };
    };
  }
}
