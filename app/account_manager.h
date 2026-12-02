#pragma once

#include <iostream>
#include <string>
#include <vector>
#include "lifetracker.h"
#include "reminder_center.h"

// Un rand din data/accounts.csv: user,parola,data curenta,sold initial
class account_record {
private:
  std::string username;
  std::string password;
  date start_date;
  double initial_balance{0.0};

public:
  account_record() = default;
  account_record(const std::string& user, const std::string& pass, const date& start_d, double balance);

  // user si parola nu pot fi goale si nu pot contine ',' (ar strica randul din CSV)
  bool is_valid() const;

  bool belongs_to(const std::string& user) const;
  bool matches(const std::string& user, const std::string& pass) const;

  // la salvare, contul retine data la care a ramas aplicatia
  void advance_to(const date& current, double balance);

  // aplicatia contului, construita din datele lui (parola nu iese din clasa)
  lifetracker open(const budget& b, const task_tracker& tt, const calendar& cal, const roadmap& rm, const habit_tracker& ht, const fitness_tracker& ft) const;

  const std::string& get_username() const { return username; }
  const date& get_start_date() const { return start_date; }
  double get_initial_balance() const { return initial_balance; }

  // acelasi format CSV in accounts.csv si in user.txt
  friend std::ostream& operator<<(std::ostream& os, const account_record& rec);
  friend std::istream& operator>>(std::istream& is, account_record& rec);
};

class account_manager {
private:
  std::string base_dir;

  std::string accounts_file() const;
  std::string user_dir(const std::string& username) const;
  void remember_last_login(const account_record& rec) const;

public:
  explicit account_manager(const std::string& dir = "data");

  void ensure_directories(const std::string& username) const;

  std::vector<account_record> list_accounts() const;

  bool account_exists(const std::string& username) const;

  bool register_account(const account_record& rec, bool seed_demo = true);

  bool authenticate(const std::string& username, const std::string& password, account_record& out_rec) const;

  lifetracker load_user_app(const account_record& rec) const;

  void save_user_app(const lifetracker& app, double initial_balance) const;

  // regulile de alerta ale contului; pana la prima salvare se folosesc cele implicite
  reminder_center load_user_alerts(const std::string& username) const;
  void save_user_alerts(const std::string& username, const reminder_center& alerts) const;
};
