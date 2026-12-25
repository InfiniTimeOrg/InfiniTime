#include "displayapp/screens/Steps.h"
#include "displayapp/screens/StepsHistory.h"
#include "displayapp/screens/StepsToday.h"

using namespace Pinetime::Applications::Screens;

Steps::Steps(DisplayApp* app,
             Controllers::MotionController& motionController,
             Controllers::Settings& settingsController,
             const Controllers::DateTime& dateTimeController)
  : motionController {motionController},
    settingsController {settingsController},
    dateTimeController {dateTimeController},
    screens {app,
             0,
             {[this]() -> std::unique_ptr<Screen> {
                return std::make_unique<StepsToday>(this->motionController, this->settingsController);
              },
              [this]() -> std::unique_ptr<Screen> {
                return std::make_unique<StepsHistory>(this->motionController, this->settingsController, this->dateTimeController);
              }},
             ScreenListModes::UpDown} {
}

Steps::~Steps() {
  lv_obj_clean(lv_scr_act());
}

bool Steps::OnTouchEvent(TouchEvents event) {
  return screens.OnTouchEvent(event);
}
