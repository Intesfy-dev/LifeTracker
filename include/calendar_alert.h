#pragma once

#include <memory>
#include "reminder_rule.h"

// Avertizeaza pentru urmatoarele `days_ahead` zile din calendar: evenimente care se suprapun
// si zile in care ai programat mai mult de `max_busy_hours` ore.
class calendar_alert : public reminder_rule {
  private:
    int days_ahead;
    double max_busy_hours;

    std::vector<std::string> analyze(const lifetracker& app) const override;
    void print_details(std::ostream& os) const override;
    void write_settings(std::ostream& os) const override;

  public:
    calendar_alert(int days, double busy_hours);

    std::unique_ptr<reminder_rule> clone() const override;
};
