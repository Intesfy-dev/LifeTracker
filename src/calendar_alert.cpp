#include "calendar_alert.h"

#include <cstddef>
#include <map>
#include <sstream>
#include <utility>
#include "lt_exceptions.h"

calendar_alert::calendar_alert(int days, double busy_hours)
  : reminder_rule{"Alerta calendar", 2}, days_ahead{days}, max_busy_hours{busy_hours} {
  if(days < 0 || days > 31) throw invalid_value_error{"zile analizate", static_cast<double>(days), "trebuie sa fie intre 0 si 31"};
  if(busy_hours <= 0 || busy_hours > 24) throw invalid_value_error{"ore maxime pe zi", busy_hours, "trebuie sa fie intre 0 si 24"};
}

std::unique_ptr<reminder_rule> calendar_alert::clone() const {
  return std::make_unique<calendar_alert>(*this);
}

std::vector<std::string> calendar_alert::analyze(const lifetracker& app) const {
  std::vector<std::string> out;
  const date& today = app.get_date();

  // doar evenimentele din fereastra [azi, azi + days_ahead]
  std::vector<calendar_event> upcoming;
  for(const calendar_event& e : app.calendar_ref().get_events()){
    const int offset = today.days_until(e.get_date());
    if(offset >= 0 && offset <= days_ahead) upcoming.push_back(e);
  }

  for(std::size_t i = 0; i < upcoming.size(); i++)
    for(std::size_t j = i + 1; j < upcoming.size(); j++)
      if(upcoming[i].overlaps(upcoming[j])){
        std::ostringstream os;
        os << "\"" << upcoming[i].get_title() << "\" si \"" << upcoming[j].get_title() << "\" se suprapun pe " << upcoming[i].get_date();
        out.push_back(os.str());
      }

  // minute programate pe fiecare zi (cheia = cate zile de azi, ca zilele sa fie in ordine)
  std::map<int, std::pair<date, int>> busy;
  for(const calendar_event& e : upcoming){
    auto& slot = busy.try_emplace(today.days_until(e.get_date()), e.get_date(), 0).first->second;
    slot.second += e.get_duration();
  }
  for(const auto& [offset, day] : busy)
    if(day.second > max_busy_hours * 60){
      std::ostringstream os;
      os << day.first << " are " << day.second / 60.0 << " ore programate (maxim " << max_busy_hours << ")";
      out.push_back(os.str());
    }
  return out;
}

void calendar_alert::print_details(std::ostream& os) const {
  os << "suprapuneri si zile cu peste " << max_busy_hours << " ore programate, in urmatoarele " << days_ahead << " zile";
}

void calendar_alert::write_settings(std::ostream& os) const {
  os << "calendar," << days_ahead << "," << max_busy_hours;
}
