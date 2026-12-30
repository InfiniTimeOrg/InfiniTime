#include "displayapp/screens/StepsHistory.h"
#include <algorithm>
#include <string>
#include "components/settings/Settings.h"
#include "displayapp/InfiniTimeTheme.h"

using namespace Pinetime::Applications::Screens;
using Pinetime::Controllers::DateTime;

namespace {
  constexpr int16_t rowHeight = 34;
  constexpr int16_t barHeight = 30;
  constexpr uint32_t barWidth = 232;

  const char* DayName(DateTime::Days today, uint8_t daysAgo) {
    const int day = (static_cast<int>(today) - 1 - daysAgo + 7) % 7; // 0 = Monday
    return DateTime::DayOfWeekShortToStringLow(static_cast<DateTime::Days>(day + 1));
  }

  // One line for each bar
  lv_obj_t* CreateLabels(lv_label_align_t align) {
    lv_obj_t* label = lv_label_create(lv_scr_act(), nullptr);
    const int16_t lineHeight = lv_font_get_line_height(lv_obj_get_style_text_font(label, LV_LABEL_PART_MAIN));
    lv_obj_set_style_local_text_line_space(label, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, rowHeight - lineHeight);
    lv_label_set_align(label, align);
    lv_obj_set_auto_realign(label, true);
    return label;
  }
}

StepsHistory::StepsHistory(const Controllers::MotionController& motionController,
                           const Controllers::Settings& settingsController,
                           const Controllers::DateTime& dateTimeController)
  : motionController {motionController}, settingsController {settingsController}, dateTimeController {dateTimeController} {

  for (uint8_t i = 0; i < nbDays; i++) {
    bars[i] = lv_bar_create(lv_scr_act(), nullptr);
    lv_obj_set_size(bars[i], barWidth, barHeight);
    lv_obj_set_pos(bars[i], 0, 3 + i * rowHeight);
    lv_obj_set_style_local_bg_opa(bars[i], LV_BAR_PART_BG, LV_STATE_DEFAULT, LV_OPA_COVER);
    lv_obj_set_style_local_bg_color(bars[i], LV_BAR_PART_BG, LV_STATE_DEFAULT, Colors::bgAlt);
    lv_obj_set_style_local_radius(bars[i], LV_BAR_PART_BG, LV_STATE_DEFAULT, LV_RADIUS_CIRCLE);
    lv_obj_set_style_local_radius(bars[i], LV_BAR_PART_INDIC, LV_STATE_DEFAULT, LV_RADIUS_CIRCLE);
    lv_bar_set_range(bars[i], 0, barWidth);
  }

  dayLabels = CreateLabels(LV_LABEL_ALIGN_LEFT);
  lv_obj_align(dayLabels, bars[0], LV_ALIGN_IN_TOP_LEFT, 10, 2);
  stepsLabels = CreateLabels(LV_LABEL_ALIGN_RIGHT);
  lv_obj_align(stepsLabels, bars[0], LV_ALIGN_IN_TOP_RIGHT, -10, 2);

  pageIndicator.Create();

  Refresh();
  taskRefresh = lv_task_create(RefreshTaskCallback, LV_DISP_DEF_REFR_PERIOD, LV_TASK_PRIO_MID, this);
}

StepsHistory::~StepsHistory() {
  lv_task_del(taskRefresh);
  lv_obj_clean(lv_scr_act());
}

void StepsHistory::Refresh() {
  stepsToday = motionController.NbSteps();
  dayOfWeek = dateTimeController.DayOfWeek();
  if (!stepsToday.IsUpdated() && !dayOfWeek.IsUpdated()) {
    return;
  }

  std::string days;
  std::string steps;
  const uint32_t goal = settingsController.GetStepsGoal();
  for (uint8_t i = 0; i < nbDays; i++) {
    const uint32_t nbSteps = motionController.NbSteps(i);
    lv_bar_set_value(bars[i], std::min(nbSteps * barWidth / goal, barWidth), LV_ANIM_OFF);
    lv_obj_set_style_local_bg_color(bars[i], LV_BAR_PART_INDIC, LV_STATE_DEFAULT, nbSteps < goal ? Colors::blue : Colors::highlight);

    days += i == 0 ? "Today" : DayName(dayOfWeek.Get(), i);
    days += '\n';
    steps += std::to_string(nbSteps);
    steps += '\n';
  }
  lv_label_set_text(dayLabels, days.c_str());
  lv_label_set_text(stepsLabels, steps.c_str());
}
