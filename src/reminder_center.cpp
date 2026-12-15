#include "reminder_center.h"

#include <algorithm>
#include <fstream>
#include <set>
#include <sstream>
#include <utility>
#include "budget_alert.h"
#include "deadline_alert.h"
#include "habit_alert.h"
#include "fitness_alert.h"
#include "calendar_alert.h"
#include "lt_exceptions.h"

namespace {
  // creeaza regula pentru un rand din alerts.csv; params contine ce urmeaza dupa "tip,"
  std::unique_ptr<reminder_rule> make_rule(const std::string& kind, std::istream& params) {
    if(kind == "budget"){
      char sep = ',';
      double min_left = 0, limit = 0;
      if(params >> min_left >> sep >> limit) return std::make_unique<budget_alert>(min_left, limit);
    }
    else if(kind == "deadline"){
      int days = 0;
      if(params >> days) return std::make_unique<deadline_alert>(days);
    }
    else if(kind == "habit"){
      double min_percent = 0;
      if(params >> min_percent) return std::make_unique<habit_alert>(min_percent);
    }
    else if(kind == "fitness"){
      char sep = ',';
      double min_percent = 0;
      int rest_days = 0;
      if(params >> min_percent >> sep >> rest_days) return std::make_unique<fitness_alert>(min_percent, rest_days);
    }
    else if(kind == "calendar"){
      char sep = ',';
      int days = 0;
      double busy_hours = 0;
      if(params >> days >> sep >> busy_hours) return std::make_unique<calendar_alert>(days, busy_hours);
    }
    return nullptr;
  }
}

reminder_center::reminder_center(const reminder_center& o) {
  rules.reserve(o.rules.size());
  for(const auto& r : o.rules) rules.push_back(r->clone());
}

reminder_center& reminder_center::operator=(reminder_center o) {
  swap(*this, o);
  return *this;
}

void swap(reminder_center& a, reminder_center& b) noexcept {
  using std::swap;
  swap(a.rules, b.rules);
}

reminder_center reminder_center::with_defaults() {
  reminder_center rc;
  rc.add_rule(budget_alert{200, 2500});
  rc.add_rule(deadline_alert{3});
  rc.add_rule(habit_alert{50});
  return rc;
}

reminder_center reminder_center::load(const std::string& path) {
  std::ifstream file{path};
  if(!file) throw data_file_error{path, "nu poate fi deschis"};

  reminder_center rc;
  std::string line;
  while(std::getline(file, line)){
    if(!line.empty() && line.back() == '\r') line.pop_back();
    if(line.empty() || line[0] == '#') continue;
    // o regula gresita nu strica tot fisierul: e raportata si sarita
    try {
      if(!rc.add_from_settings(line)) std::cerr << path << ": regula necunoscuta \"" << line << "\"\n";
    } catch(const invalid_value_error& e) {
      std::cerr << path << ": regula respinsa \"" << line << "\" - " << e.what() << "\n";
    }
  }
  return rc;
}

void reminder_center::save(const std::string& path) const {
  std::ofstream file{path};
  file << "# tip,parametri - " << known_formats() << "\n";
  for(const auto& r : rules) r->save_settings(file);
}

std::string reminder_center::known_formats() {
  return "budget,sold_minim,limita_lunara | deadline,zile_inainte | habit,consistenta_minima_% | fitness,procent_minim_kcal,zile_maxime_pauza | calendar,zile_analizate,ore_maxime_pe_zi";
}

void reminder_center::add_rule(const reminder_rule& r) {
  rules.push_back(r.clone());
}

bool reminder_center::add_from_settings(const std::string& row) {
  std::istringstream in{row};
  std::string kind;
  std::getline(in, kind, ',');
  std::unique_ptr<reminder_rule> rule = make_rule(kind, in);
  if(!rule) return false;
  rules.push_back(std::move(rule));
  return true;
}

std::vector<std::string> reminder_center::run_all(const lifetracker& app) const {
  std::vector<std::pair<int, std::string>> found;
  for(const auto& r : rules)
    for(const std::string& msg : r->evaluate(app))
      found.emplace_back(r->get_priority(), msg);

  std::stable_sort(found.begin(), found.end(), [](const auto& a, const auto& b){ return a.first < b.first; });

  // doua reguli care se suprapun (ex: deadline la 3 si la 7 zile) nu repeta acelasi mesaj
  std::vector<std::string> out;
  std::set<std::string> seen;
  for(const auto& p : found)
    if(seen.insert(p.second).second) out.push_back(p.second);
  return out;
}

int reminder_center::adapt_to_forecast(const lifetracker& app, int months_ahead) {
  const budget& b = app.budget_ref();
  const date& today = app.get_date();
  double net = 0;
  for(const transaction& t : b.get_transactions())
    if(t.in_month(today)) net += t.signed_amount();
  const double projected = b.get_left() + net * months_ahead;
  if(projected >= 0) return 0;

  int changed = 0;
  for(auto& r : rules)
    if(auto* ba = dynamic_cast<budget_alert*>(r.get())){
      ba->tighten(1.5);
      changed++;
    }
  return changed;
}

std::ostream& operator<<(std::ostream& os, const reminder_center& rc) {
  os << "Centru de alerte (" << rc.rules.size() << " reguli):\n";
  for(const auto& r : rc.rules) os << "  " << *r;
  return os;
}
