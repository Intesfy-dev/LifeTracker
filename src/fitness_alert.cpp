#include "fitness_alert.h"

#include <sstream>
#include "lt_exceptions.h"

fitness_alert::fitness_alert(double min_percent, int rest_days)
  : reminder_rule{"Alerta fitness", 3}, min_goal_percent{min_percent}, max_rest_days{rest_days} {
  if(min_percent < 0 || min_percent > 100) throw invalid_value_error{"procent minim din obiectiv", min_percent, "trebuie sa fie intre 0 si 100"};
  if(rest_days < 1 || rest_days > 30) throw invalid_value_error{"zile de pauza", static_cast<double>(rest_days), "trebuie sa fie intre 1 si 30"};
}

std::unique_ptr<reminder_rule> fitness_alert::clone() const {
  return std::make_unique<fitness_alert>(*this);
}

std::vector<std::string> fitness_alert::analyze(const lifetracker& app) const {
  std::vector<std::string> out;
  const fitness_tracker& ft = app.fitness_ref();
  const date& today = app.get_date();

  // cea mai mica pauza pana azi = ultimul antrenament (cele programate in viitor nu conteaza)
  int rest = -1;
  for(const workout_session& s : ft.get_sessions()){
    const int gap = s.get_date().days_until(today);
    if(gap >= 0 && (rest < 0 || gap < rest)) rest = gap;
  }
  if(rest < 0)
    out.push_back("niciun antrenament inregistrat pana azi");
  else if(rest > max_rest_days){
    std::ostringstream os;
    os << "ultimul antrenament a fost acum " << rest << " zile (pauza maxima: " << max_rest_days << ")";
    out.push_back(os.str());
  }

  const double done = ft.goal_completion(today);
  if(done < min_goal_percent){
    std::ostringstream os;
    os << "saptamana asta ai atins doar " << done << "% din obiectivul de calorii (minim " << min_goal_percent << "%)";
    out.push_back(os.str());
  }
  return out;
}

void fitness_alert::print_details(std::ostream& os) const {
  os << "minim " << min_goal_percent << "% din obiectivul saptamanal, zile de pauza: cel mult " << max_rest_days;
}

void fitness_alert::write_settings(std::ostream& os) const {
  os << "fitness," << min_goal_percent << "," << max_rest_days;
}
