#pragma once

#include <memory>
#include "reminder_rule.h"

// Avertizeaza cand obiectivul saptamanal de calorii e sub un procent minim
// sau cand au trecut prea multe zile de la ultimul antrenament.
class fitness_alert : public reminder_rule {
  private:
    double min_goal_percent;  // procent din obiectivul saptamanal de kcal, 0..100
    int max_rest_days;

    std::vector<std::string> analyze(const lifetracker& app) const override;
    void print_details(std::ostream& os) const override;
    void write_settings(std::ostream& os) const override;

  public:
    fitness_alert(double min_percent, int rest_days);

    std::unique_ptr<reminder_rule> clone() const override;
};
