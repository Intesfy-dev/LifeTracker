#include "account_manager.h"
#include "io_utils.h"
#include "lt_exceptions.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>

namespace fs = std::filesystem;

// citirea/scrierea fisierelor CSV; folosite doar aici, deci raman locale fisierului
namespace {
  template<typename T>
  std::vector<T> load_all(const std::string& path){
    std::vector<T> items;
    std::ifstream file{path};
    if(!file) std::cerr << "Cannot open " << path << "\n";
    std::string line;
    while(std::getline(file, line)){
      if(!line.empty() && line.back() == '\r') line.pop_back();
      if(line.empty() || line[0] == '#') continue;
      T item;
      if(parse_line(line, item)) items.push_back(item);
      else std::cerr << path << ": skipped \"" << line << "\"\n";
    }
    return items;
  }

  // perechea lui load_all: un rand de antet (comentariu) si cate un rand pentru fiecare obiect;
  // write_row stie ce campuri scrie pentru tipul T
  template<typename T, typename RowWriter>
  void save_all(const std::string& path, const std::string& header, const std::vector<T>& items, RowWriter write_row){
    std::ofstream file{path};
    if(!file) std::cerr << "Cannot write " << path << "\n";
    file << "# " << header << "\n";
    for(const T& item : items){
      write_row(file, item);
      file << "\n";
    }
  }
}

account_record::account_record(const std::string& user, const std::string& pass, const date& start_d, double balance)
  : username{user}, password{pass}, start_date{start_d}, initial_balance{balance} {}

bool account_record::is_valid() const {
  return !username.empty() && !password.empty()
      && username.find(',') == std::string::npos && password.find(',') == std::string::npos;
}

bool account_record::belongs_to(const std::string& user) const {
  return username == user;
}

void account_record::advance_to(const date& current, double balance) {
  start_date = current;
  initial_balance = balance;
}

lifetracker account_record::open(const budget& b, const task_tracker& tt, const calendar& cal, const roadmap& rm, const habit_tracker& ht, const fitness_tracker& ft) const {
  return lifetracker{username, password, start_date, b, tt, cal, rm, ht, ft};
}

std::ostream& operator<<(std::ostream& os, const account_record& rec) {
  return os << rec.username << "," << rec.password << "," << rec.start_date << "," << rec.initial_balance;
}

std::istream& operator>>(std::istream& is, account_record& rec) {
  char sep = ',';
  std::getline(is, rec.username, ',');
  std::getline(is, rec.password, ',');
  return is >> rec.start_date >> sep >> rec.initial_balance;
}

account_manager::account_manager(const std::string& dir) : base_dir{dir} {
  fs::create_directories(base_dir);
  fs::create_directories(base_dir + "/users");

  // Daca nu exista accounts.csv, dar exista user.txt, importam contul implicit
  if (!fs::exists(accounts_file()) && fs::exists(base_dir + "/user.txt")) {
    std::ifstream uf{base_dir + "/user.txt"};
    account_record rec;
    if (uf >> rec) {
      register_account(rec, true);
    }
  }
}

std::string account_manager::accounts_file() const {
  return base_dir + "/accounts.csv";
}

std::string account_manager::user_dir(const std::string& username) const {
  return base_dir + "/users/" + username;
}

// data/user.txt tine mereu ultimul cont folosit (il citeste si modul demo)
void account_manager::remember_last_login(const account_record& rec) const {
  std::ofstream out{base_dir + "/user.txt"};
  out << rec << "\n";
}

void account_manager::ensure_directories(const std::string& username) const {
  fs::create_directories(user_dir(username));
}

std::vector<account_record> account_manager::list_accounts() const {
  if (!fs::exists(accounts_file())) return {};
  return load_all<account_record>(accounts_file());
}

bool account_manager::account_exists(const std::string& username) const {
  for (const auto& a : list_accounts()) {
    if (a.belongs_to(username)) return true;
  }
  return false;
}

bool account_manager::register_account(const account_record& rec, bool seed_demo) {
  if (!rec.is_valid() || account_exists(rec.get_username())) return false;

  ensure_directories(rec.get_username());
  std::ofstream out{accounts_file(), std::ios::app};
  out << rec << "\n";

  remember_last_login(rec);

  const std::string udir = user_dir(rec.get_username());
  const std::vector<std::string> files = {
    "transactions.csv", "goals.csv", "tasks.csv", "events.csv", "roadmap.csv", "habits.csv", "workouts.csv"
  };

  for (const auto& fname : files) {
    const std::string target = udir + "/" + fname;
    const std::string template_path = base_dir + "/" + fname;
    if (seed_demo && fs::exists(template_path)) {
      fs::copy_file(template_path, target, fs::copy_options::overwrite_existing);
    } else if (!fs::exists(target)) {
      std::ofstream empty_f{target};
    }
  }
  return true;
}

account_record account_manager::find_account(const std::string& username) const {
  for (const auto& a : list_accounts()) {
    if (a.belongs_to(username)) return a;
  }
  throw auth_error{username};
}

lifetracker account_manager::load_user_app(const account_record& rec) const {
  std::string udir = user_dir(rec.get_username());
  if (!fs::exists(udir)) {
    udir = base_dir;
  }

  auto txs = load_all<transaction>(udir + "/transactions.csv");
  auto goals = load_all<money_goal>(udir + "/goals.csv");
  auto tasks = load_all<task>(udir + "/tasks.csv");
  auto events = load_all<calendar_event>(udir + "/events.csv");
  auto nodes = load_all<roadmap_node>(udir + "/roadmap.csv");
  auto habits = load_all<habit>(udir + "/habits.csv");
  auto workouts = load_all<workout_session>(udir + "/workouts.csv");

  // un cont fara roadmap porneste de la unul minimal, ca sa aiba unde adauga sub-probleme
  if (nodes.empty()) {
    nodes = load_all<roadmap_node>(base_dir + "/roadmap_start.csv");
  }

  budget b{rec.get_initial_balance(), txs, goals};
  task_tracker tt{tasks};
  calendar cal{rec.get_username() + "@gmail.com", events};
  roadmap rm{"Launch Life Tracker", nodes};
  habit_tracker ht{habits};
  fitness_tracker ft{2500, workouts};

  return rec.open(b, tt, cal, rm, ht, ft);
}

void account_manager::save_user_app(const lifetracker& app, double initial_balance) const {
  const std::string udir = user_dir(app.get_user());
  ensure_directories(app.get_user());

  // 1. Contul retine data curenta (accounts.csv + user.txt)
  std::vector<account_record> all = list_accounts();
  for (auto& a : all) {
    if (a.belongs_to(app.get_user())) {
      a.advance_to(app.get_date(), initial_balance);
      remember_last_login(a);
    }
  }
  save_all(accounts_file(), "user,password,d.m.y,initial_balance", all,
    [](std::ostream& out, const account_record& a) { out << a; });

  // 2. Fisierele contului, in acelasi format pe care il citeste load_user_app
  save_all(udir + "/transactions.csv", "title,category,d.m.y,amount,membership,win", app.budget_ref().get_transactions(),
    [](std::ostream& out, const transaction& t) {
      out << t.get_title() << "," << t.category_name() << "," << t.get_date() << ","
          << t.raw_amount() << "," << (t.is_membership() ? 1 : 0) << "," << (t.is_win() ? 1 : 0);
    });

  save_all(udir + "/goals.csv", "title,money,d.m.y", app.budget_ref().get_goals(),
    [](std::ostream& out, const money_goal& g) {
      out << g.get_title() << "," << g.get_money() << "," << g.get_deadline();
    });

  save_all(udir + "/tasks.csv", "title,description,urgency,d.m.y,progress", app.tasks_ref().get_tasks(),
    [](std::ostream& out, const task& t) {
      out << t.get_title() << "," << t.get_description() << "," << t.get_urgency() << ","
          << t.get_deadline() << "," << (t.is_done() ? 100.0 : t.get_progress());
    });

  save_all(udir + "/events.csv", "title,d.m.y,start_hour,duration_min,synced", app.calendar_ref().get_events(),
    [](std::ostream& out, const calendar_event& e) {
      out << e.get_title() << "," << e.get_date() << "," << e.get_start_hour() << ","
          << e.get_duration() << "," << (e.is_synced() ? 1 : 0);
    });

  save_all(udir + "/roadmap.csv", "id,parent_id,title,weight,done", app.roadmap_ref().get_nodes(),
    [](std::ostream& out, const roadmap_node& n) {
      out << n.get_id() << "," << n.get_parent() << "," << n.get_title() << ","
          << n.get_weight() << "," << (n.is_done() ? 1 : 0);
    });

  save_all(udir + "/habits.csv", "title,category,target_days_per_week,current_streak,best_streak,last_completed", app.habits_ref().get_habits(),
    [](std::ostream& out, const habit& h) {
      out << h.get_title() << "," << h.get_category() << "," << h.get_target_days() << ","
          << h.get_streak() << "," << h.get_best_streak() << "," << h.get_last_completed();
    });

  save_all(udir + "/workouts.csv", "title,sport,duration_min,calories,intensity,d.m.y", app.fitness_ref().get_sessions(),
    [](std::ostream& out, const workout_session& w) {
      out << w.get_title() << "," << w.get_sport() << "," << w.get_duration() << ","
          << w.get_calories() << "," << w.get_intensity() << "," << w.get_date();
    });
}

reminder_center account_manager::load_user_alerts(const std::string& username) const {
  const std::string own_rules = user_dir(username) + "/alerts.csv";
  if (fs::exists(own_rules)) return reminder_center::load(own_rules);
  // contul nu si-a salvat inca regulile: porneste de la cele din data/alerts.csv
  return reminder_center::load(base_dir + "/alerts.csv");
}

void account_manager::save_user_alerts(const std::string& username, const reminder_center& alerts) const {
  ensure_directories(username);
  alerts.save(user_dir(username) + "/alerts.csv");
}
