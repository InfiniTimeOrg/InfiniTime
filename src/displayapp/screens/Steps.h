#pragma once

#include <memory>
#include "displayapp/apps/Apps.h"
#include "displayapp/Controllers.h"
#include "displayapp/screens/Screen.h"
#include "displayapp/screens/ScreenList.h"
#include "displayapp/screens/Symbols.h"

namespace Pinetime {
  namespace Applications {
    namespace Screens {
      class Steps : public Screen {
      public:
        Steps(DisplayApp* app,
              Controllers::MotionController& motionController,
              Controllers::Settings& settingsController,
              const Controllers::DateTime& dateTimeController);
        ~Steps() override;

        bool OnTouchEvent(TouchEvents event) override;

      private:
        Controllers::MotionController& motionController;
        Controllers::Settings& settingsController;
        const Controllers::DateTime& dateTimeController;

        ScreenList<2> screens;
      };
    }

    template <>
    struct AppTraits<Apps::Steps> {
      static constexpr Apps app = Apps::Steps;
      static constexpr const char* icon = Screens::Symbols::shoe;

      static Screens::Screen* Create(AppControllers& controllers) {
        return new Screens::Steps(controllers.displayApp,
                                  controllers.motionController,
                                  controllers.settingsController,
                                  controllers.dateTimeController);
      };

      static bool IsAvailable(Pinetime::Controllers::FS& /*filesystem*/) {
        return true;
      };
    };
  }
}
