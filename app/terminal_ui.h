#pragma once

#include <string>
#include "account_manager.h"
#include "reminder_center.h"

class terminal_ui {
private:
  account_manager& mgr;

  static void clear_screen();
  static void print_banner(const std::string& subtitle);
  static void print_option(int key, const std::string& label);
  static void pause_prompt();

  void log_in();
  void sign_up();
  void list_accounts() const;

  void run_dashboard(lifetracker& app, double initial_balance);

  // cate un submeniu pentru fiecare modul al aplicatiei
  void budget_menu(lifetracker& app, double initial_balance);
  void tasks_menu(lifetracker& app, double initial_balance);
  void calendar_menu(lifetracker& app, double initial_balance);
  void roadmap_menu(lifetracker& app, double initial_balance);
  void habits_menu(lifetracker& app, double initial_balance);
  static void alerts_menu(const lifetracker& app, reminder_center& alerts);

  // salveaza contul dupa o modificare si confirma in interfata
  void save_and_confirm(const lifetracker& app, double initial_balance, const std::string& message) const;

public:
  explicit terminal_ui(account_manager& m);
  int run();
};
