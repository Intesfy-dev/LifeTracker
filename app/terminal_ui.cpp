#include "terminal_ui.h"
#include "io_utils.h"
#include "lt_exceptions.h"

#include <iomanip>
#include <iostream>
#include <sstream>
#include <string_view>

// culorile interfetei: constante de compilare (constexpr), nu variabile globale
namespace ansi {
  constexpr std::string_view bg_dark   = "\033[48;2;28;30;29m";
  constexpr std::string_view bg_card   = "\033[48;2;35;37;36m";
  constexpr std::string_view fg_white  = "\033[38;2;244;244;246m";
  constexpr std::string_view fg_neon   = "\033[38;2;0;230;91m";
  constexpr std::string_view fg_muted  = "\033[38;2;142;146;144m";
  constexpr std::string_view bold      = "\033[1m";
  constexpr std::string_view reset     = "\033[0m";
}

namespace {
  template<typename T>
  bool read_item(const std::string& prompt, T& item){
    std::string line;
    std::cout << prompt;
    std::getline(std::cin >> std::ws, line);
    if(!line.empty() && line.back() == '\r') line.pop_back();
    std::cout << "\n";
    if(parse_line(line, item)) return true;
    std::cout << "Invalid input\n";
    return false;
  }

  // citeste o comanda numerica si consuma restul randului; false cand s-a terminat input-ul (EOF)
  bool read_command(int& cmd) {
    while (!(std::cin >> cmd)) {
      if (std::cin.eof()) return false;
      std::cin.clear();
      std::cin.ignore(1000, '\n');
    }
    std::cin.ignore(1000, '\n');
    return true;
  }

  // optiune dintr-un submeniu; la EOF intoarce 0 (= inapoi)
  int read_option() {
    int opt = 0;
    return read_command(opt) ? opt : 0;
  }

  std::string read_text(const std::string& prompt) {
    std::cout << prompt;
    std::string text;
    std::getline(std::cin, text);
    return text;
  }

  // Afiseaza lista numerotata si cere numarul de ordine al elementului ales (implicit pentru stergere);
  // intoarce indexul 0-based sau -1 daca e anulat/invalid
  template<typename T>
  int choose_index(const std::string& what, const std::vector<T>& items, const std::string& action = "sters") {
    if (items.empty()) {
      std::cout << "Nu exista nimic de " << action << " la " << what << ".\n";
      return -1;
    }
    for (std::size_t i = 0; i < items.size(); ++i) std::cout << "  " << i + 1 << ". " << items[i];
    std::cout << "Numarul de ordine (1-" << items.size() << ", 0 = anuleaza) pentru " << what << ": ";
    const int k = read_option();
    if (k < 1 || k > static_cast<int>(items.size())) {
      std::cout << "Anulat.\n";
      return -1;
    }
    return k - 1;
  }
}

terminal_ui::terminal_ui(account_manager& m) : mgr{m} {}

void terminal_ui::clear_screen() {
  std::cout << ansi::bg_dark << ansi::fg_white << "\033[2J\033[H";
}

void terminal_ui::print_banner(const std::string& subtitle) {
  clear_screen();
  std::cout << ansi::bg_card << ansi::fg_white << ansi::bold
            << "╭──────────────────────────────────────────────────────────────────────────────╮\n"
            << "│  " << ansi::fg_neon << "▍" << ansi::fg_white << "  ⏻  L I F E   T R A C K E R     │\n"
            << "│  " << ansi::fg_neon << "▍" << ansi::fg_muted << "  " << std::left << std::setw(73) << subtitle << ansi::fg_white << "│\n"
            << "╰──────────────────────────────────────────────────────────────────────────────╯"
            << ansi::reset << ansi::bg_dark << ansi::fg_white << "\n\n";
}

// optiunea 0 (iesire / deconectare) e afisata estompat
void terminal_ui::print_option(int key, const std::string& label) {
  std::cout << ansi::fg_neon << "  ▍ [" << key << "] " << (key == 0 ? ansi::fg_muted : ansi::fg_white) << label << "\n";
}

void terminal_ui::pause_prompt() {
  std::cout << "\n" << ansi::fg_muted << "Apasa [ENTER] pentru a continua..." << ansi::reset << ansi::bg_dark << ansi::fg_white;
  std::string dummy;
  std::getline(std::cin, dummy);
}

void terminal_ui::save_and_confirm(const lifetracker& app, double initial_balance, const std::string& message) const {
  mgr.save_user_app(app, initial_balance);
  std::cout << "✓ " << message << "\n";
}

int terminal_ui::run() {
  while (true) {
    print_banner("AUTENTIFICARE & CONTROL CONTURI ");
    print_option(1, "Autentificare in cont existent (Login)");
    print_option(2, "Creare cont nou (Sign Up)");
    print_option(3, "Lista conturi inregistrate");
    print_option(0, "Iesire din aplicatie (OFF)");
    std::cout << "\n" << ansi::fg_neon << "  ⏻ Alege optiunea: " << ansi::fg_white;

    int opt = -1;
    if (!read_command(opt)) return 0;

    if (opt == 0) {
      std::cout << ansi::reset << "\nLa revedere!\n";
      return 0;
    } else if (opt == 1) {
      log_in();
    } else if (opt == 2) {
      sign_up();
    } else if (opt == 3) {
      list_accounts();
    }
  }
}

void terminal_ui::log_in() {
  const std::string u = read_text("\nUtilizator: ");
  const std::string p = read_text("Parola: ");

  try {
    const account_record rec = mgr.find_account(u);
    lifetracker app = mgr.load_user_app(rec);
    if (!app.login(u, p)) throw auth_error{u};
    run_dashboard(app, rec.get_initial_balance());
  } catch (const auth_error& e) {
    std::cout << "\n✕ " << e.what() << "\n";
    pause_prompt();
  }
}

void terminal_ui::sign_up() {
  const std::string u = read_text("\nNume utilizator nou: ");
  const std::string p = read_text("Parola: ");
  const std::string date_str = read_text("Data de inceput (z.l.a, ex: 17.11.2026): ");
  double bal = 0;
  char seed_ch = 'd';
  std::cout << "Sold initial buget (RON): ";
  std::cin >> bal;
  std::cout << "Populam contul cu date demo initiale? [ON=d / OFF=n]: ";
  std::cin >> seed_ch;
  std::cin.ignore(1000, '\n');

  date d{17, 11, 2026};
  parse_line(date_str, d);
  const bool seed = (seed_ch == 'd' || seed_ch == 'D' || seed_ch == 'y' || seed_ch == 'Y');

  const account_record rec{u, p, d, bal};
  if (mgr.register_account(rec, seed)) {
    std::cout << "\n✓ Contul '" << u << "' a fost activat (ON)! Te conectam automat...\n";
    pause_prompt();
    lifetracker app = mgr.load_user_app(rec);
    run_dashboard(app, rec.get_initial_balance());
  } else {
    std::cout << "\n✕ Eroare: Contul exista deja sau datele sunt invalide (fara campuri goale sau virgule)!\n";
    pause_prompt();
  }
}

void terminal_ui::list_accounts() const {
  std::cout << "\nConturi disponibile:\n";
  for (const auto& a : mgr.list_accounts()) {
    std::cout << "  " << ansi::fg_neon << "▍ " << ansi::fg_white << a.get_username()
              << ansi::fg_muted << " (Data: " << a.get_start_date() << ", Sold initial: " << a.get_initial_balance() << " RON)\n" << ansi::fg_white;
  }
  pause_prompt();
}

void terminal_ui::run_dashboard(lifetracker& app, double initial_balance) {
  reminder_center alerts = mgr.load_user_alerts(app.get_user());
  while (true) {
    std::ostringstream sub;
    sub << "CONT: " << app.get_user() << "  |  DATA: " << app.get_date()
        << " (" << app.get_date().weekday_name() << ")  |  LIFE SCORE: "
        << std::fixed << std::setprecision(0) << app.life_score() << "%";
    print_banner(sub.str());

    std::cout << ansi::bg_card
              << "  " << ansi::fg_neon << "▍" << ansi::fg_muted << " Buget: " << ansi::fg_neon << std::fixed << std::setprecision(0) << app.budget_ref().get_left() << " RON"
              << "   " << ansi::fg_neon << "▍" << ansi::fg_muted << " Tasks: " << ansi::fg_white << app.tasks_ref().completion() << "%"
              << "   " << ansi::fg_neon << "▍" << ansi::fg_muted << " Roadmap: " << ansi::fg_neon << app.roadmap_ref().overall_progress() << "%"
              << "   " << ansi::fg_neon << "▍" << ansi::fg_muted << " Habits: " << ansi::fg_white << app.habits_ref().average_consistency() << "%"
              << ansi::reset << ansi::bg_dark << ansi::fg_white << "\n\n";

    print_option(1, "Raport Complet Dashboard (Summary)");
    print_option(2, "Buget: Adauga Tranzactie / Obiectiv Financiar & Rapoarte");
    print_option(3, "Tasks: Adauga / Finalizeaza / Comparatie Binara (Rank Level)");
    print_option(4, "Calendar: Adauga Eveniment / Rezolva Conflicte / Sync Google (.ics)");
    print_option(5, "Roadmap: Afiseaza Arbore / Split Sub-problema / Completeaza Pas");
    print_option(6, "Habits & Fitness: Check-in Obicei / Adauga Antrenament");
    print_option(7, "Avanseaza la Ziua Urmatoare (+1 Day)");
    print_option(8, "Alerte Inteligente: Vezi Alerte / Adauga Regula");
    print_option(0, "Salveaza & Deconectare (OFF)");
    std::cout << "\n" << ansi::fg_neon << "  ⏻ Comanda: " << ansi::fg_white;

    int cmd = -1;
    if (!read_command(cmd)) break;

    if (cmd == 0) {
      mgr.save_user_app(app, initial_balance);
      mgr.save_user_alerts(app.get_user(), alerts);
      break;
    } else if (cmd == 1) {
      std::cout << "\n";
      app.summary();
    } else if (cmd == 2) {
      budget_menu(app, initial_balance);
    } else if (cmd == 3) {
      tasks_menu(app, initial_balance);
    } else if (cmd == 4) {
      calendar_menu(app, initial_balance);
    } else if (cmd == 5) {
      roadmap_menu(app, initial_balance);
    } else if (cmd == 6) {
      habits_menu(app, initial_balance);
    } else if (cmd == 7) {
      app.next_day();
      mgr.save_user_app(app, initial_balance);
      std::cout << "\n» Data curenta a avansat la " << app.get_date() << "!\n";
    } else if (cmd == 8) {
      alerts_menu(app, alerts);
    } else {
      continue;
    }
    pause_prompt();
  }
}

void terminal_ui::budget_menu(lifetracker& app, double initial_balance) {
  std::cout << "\n[1] Adauga Tranzactie  [2] Adauga Obiectiv (Money Goal)  [3] Vezi Raport Buget  [4] Sterge Tranzactie  [5] Sterge Obiectiv  [6] Prelungeste Obiectiv: ";
  const int opt = read_option();
  budget& b = app.budget_ref();

  if (opt == 1) {
    transaction tx;
    if (read_item("Format (titlu,categorie,z.l.a,suma,abonament 0/1,win 0/1): ", tx)) {
      app.add_transaction(tx);
      save_and_confirm(app, initial_balance, "Tranzactie adaugata!");
    }
  } else if (opt == 2) {
    money_goal mg;
    if (read_item("Format (titlu,suma_tinta,z.l.a): ", mg)) {
      b.add_goal(mg);
      save_and_confirm(app, initial_balance, "Obiectiv financiar adaugat!");
    }
  } else if (opt == 4) {
    const int k = choose_index("tranzactie", b.get_transactions());
    if (k >= 0 && b.remove_transaction(static_cast<std::size_t>(k)))
      save_and_confirm(app, initial_balance, "Tranzactie stearsa, soldul a fost recalculat.");
  } else if (opt == 5) {
    const int k = choose_index("obiectiv", b.get_goals());
    if (k >= 0 && b.remove_goal(static_cast<std::size_t>(k)))
      save_and_confirm(app, initial_balance, "Obiectiv sters.");
  } else if (opt == 6) {
    const int k = choose_index("obiectiv", b.get_goals(), "prelungit");
    if (k < 0) return;
    std::cout << "Cu cate zile prelungesti termenul: ";
    if (b.extend_goal(static_cast<std::size_t>(k), read_option()))
      save_and_confirm(app, initial_balance, "Termen prelungit.");
    else
      std::cout << "✕ Numarul de zile trebuie sa fie pozitiv.\n";
  } else {
    std::cout << "\n" << b << "\n";
    b.full_report(app.get_date());
  }
}

void terminal_ui::tasks_menu(lifetracker& app, double initial_balance) {
  std::cout << "\n[1] Adauga Task  [2] Finalizeaza Task  [3] Rank Level (Comparatii Binare)  [4] Focus Plan  [5] Redeschide Task  [6] Sterge Task  [7] Amana Task: ";
  const int opt = read_option();
  task_tracker& tasks = app.tasks_ref();

  if (opt == 1) {
    task t;
    if (read_item("Format (titlu,descriere,nivel 1-3,z.l.a,progres): ", t)) {
      app.add_task(t);
      save_and_confirm(app, initial_balance, "Task adaugat!");
    }
  } else if (opt == 2) {
    const std::string title = read_text("Titlul task-ului finalizat: ");
    if (tasks.complete(title)) save_and_confirm(app, initial_balance, "Task marcat ca finalizat!");
    else std::cout << "✕ Task-ul nu a fost gasit.\n";
  } else if (opt == 3) {
    std::cout << "Nivelul de prioritizat (1-" << task::levels() << "): ";
    tasks.rank_level(read_option());
    mgr.save_user_app(app, initial_balance);
  } else if (opt == 5) {
    const std::string title = read_text("Titlul task-ului de redeschis (anuleaza Finalizat): ");
    if (tasks.reopen(title, app.get_date())) save_and_confirm(app, initial_balance, "Task redeschis!");
    else std::cout << "✕ Nu exista un task finalizat cu acest titlu.\n";
  } else if (opt == 6) {
    const int k = choose_index("task", tasks.get_tasks());
    if (k >= 0) {
      const task& chosen = tasks.get_tasks()[static_cast<std::size_t>(k)];
      const std::string title = chosen.get_title();
      const date deadline = chosen.get_deadline();
      if (tasks.remove_task(title, deadline)) save_and_confirm(app, initial_balance, "Task sters.");
    }
  } else if (opt == 7) {
    const std::string title = read_text("Titlul task-ului de amanat: ");
    std::cout << "Cu cate zile: ";
    if (tasks.postpone(title, read_option())) save_and_confirm(app, initial_balance, "Termen mutat!");
    else std::cout << "✕ Nu exista un task nefinalizat cu acest titlu (sau zile <= 0).\n";
  } else {
    std::cout << "\n" << tasks << "\n";
    tasks.focus_plan(app.get_date(), 5);
  }
}

void terminal_ui::calendar_menu(lifetracker& app, double initial_balance) {
  std::cout << "\n[1] Adauga Eveniment  [2] Auto-Resolve Conflicte  [3] Sync Deadlines & Google (.ics)  [4] Sterge Eveniment  [5] Muta Eveniment: ";
  const int opt = read_option();
  calendar& cal = app.calendar_ref();

  if (opt == 1) {
    calendar_event ev;
    if (read_item("Format (titlu,z.l.a,ora_start,durata_min,synced 0/1): ", ev)) {
      app.add_event(ev);
      save_and_confirm(app, initial_balance, "Eveniment adaugat!");
    }
  } else if (opt == 2) {
    std::cout << "Conflicte gasite: " << cal.detect_conflicts() << "\n";
    const int resolved = cal.auto_resolve_conflicts();
    save_and_confirm(app, initial_balance, "Conflicte rezolvate automat: " + std::to_string(resolved));
  } else if (opt == 4) {
    const int k = choose_index("eveniment", cal.get_events());
    if (k >= 0 && cal.remove_event(static_cast<std::size_t>(k)))
      save_and_confirm(app, initial_balance, "Eveniment sters.");
  } else if (opt == 5) {
    const std::string title = read_text("Titlul evenimentului: ");
    date new_date;
    if (!parse_line(read_text("Data noua (z.l.a): "), new_date)) {
      std::cout << "✕ Data invalida.\n";
      return;
    }
    std::cout << "Ora de inceput (0-23): ";
    if (cal.modify_event(title, new_date, read_option())) save_and_confirm(app, initial_balance, "Eveniment mutat!");
    else std::cout << "✕ Evenimentul nu a fost gasit.\n";
  } else {
    app.sync_deadlines("data/gcal_sync.ics");
    mgr.save_user_app(app, initial_balance);
  }
}

void terminal_ui::roadmap_menu(lifetracker& app, double initial_balance) {
  roadmap& rm = app.roadmap_ref();
  std::cout << "\n";
  rm.render_tree();
  rm.print_critical_path();
  std::cout << "\n[1] Split Sub-problema  [2] Completeaza Pas  [3] Redeschide Pas  [4] Sterge Nod  [0] Inapoi: ";
  const int opt = read_option();

  if (opt == 1) {
    const std::string parent = read_text("Titlu nod parinte: ");
    const std::string sub_title = read_text("Titlu sub-problema noua: ");
    double w = 1.0;
    std::cout << "Pondere (weight, ex 1.5): ";
    std::cin >> w;
    std::cin.ignore(1000, '\n');
    if (rm.split_problem(parent, sub_title, w)) save_and_confirm(app, initial_balance, "Sub-problema adaugata in arbore!");
    else std::cout << "✕ Nodul parinte nu a fost gasit.\n";
  } else if (opt == 2) {
    const std::string step = read_text("Titlu pas finalizat: ");
    if (rm.complete_step(step)) save_and_confirm(app, initial_balance, "Pas completat!");
    else std::cout << "✕ Pasul nu a fost gasit sau este deja gata.\n";
  } else if (opt == 3) {
    const std::string step = read_text("Titlu pas de redeschis: ");
    if (rm.reopen_step(step)) save_and_confirm(app, initial_balance, "Pas redeschis (si sub-pasii lui, daca are)!");
    else std::cout << "✕ Nu exista un pas finalizat cu acest titlu.\n";
  } else if (opt == 4) {
    const std::string step = read_text("Titlu nod de sters (se sterg si sub-nodurile): ");
    const int removed = rm.remove_step(step);
    if (removed > 0) save_and_confirm(app, initial_balance, "Noduri sterse: " + std::to_string(removed));
    else std::cout << "✕ Nodul nu a fost gasit.\n";
  }
}

void terminal_ui::habits_menu(lifetracker& app, double initial_balance) {
  std::cout << "\n[1] Check-in Obicei Azi  [2] Adauga Obicei Nou  [3] Adauga Antrenament  [4] Anuleaza Check-in Azi  [5] Sterge Obicei  [6] Sterge Antrenament: ";
  const int opt = read_option();

  if (opt == 1) {
    std::cout << app.habits_ref();
    const std::string htitle = read_text("\nTitlul obiceiului: ");
    if (app.check_in_habit(htitle)) save_and_confirm(app, initial_balance, "Streak actualizat!");
    else std::cout << "✕ Obiceiul nu a fost gasit.\n";
  } else if (opt == 2) {
    habit h;
    if (read_item("Format (titlu,categorie,zile_pe_sapt,streak,best_streak,z.l.a): ", h)) {
      app.add_habit(h);
      save_and_confirm(app, initial_balance, "Obicei adaugat!");
    }
  } else if (opt == 3) {
    workout_session ws;
    if (read_item("Format (titlu,sport,durata_min,calorii,intensitate 1-10,z.l.a): ", ws)) {
      app.add_workout(ws);
      save_and_confirm(app, initial_balance, "Antrenament inregistrat!");
    }
  } else if (opt == 4) {
    std::cout << app.habits_ref();
    const std::string htitle = read_text("\nTitlul obiceiului: ");
    if (app.undo_check_in_habit(htitle)) save_and_confirm(app, initial_balance, "Check-in anulat!");
    else std::cout << "✕ Obiceiul nu exista sau nu are check-in la data curenta.\n";
  } else if (opt == 5) {
    const int k = choose_index("obicei", app.habits_ref().get_habits());
    if (k >= 0 && app.habits_ref().remove_habit(static_cast<std::size_t>(k)))
      save_and_confirm(app, initial_balance, "Obicei sters.");
  } else if (opt == 6) {
    const int k = choose_index("antrenament", app.fitness_ref().get_sessions());
    if (k >= 0 && app.fitness_ref().remove_session(static_cast<std::size_t>(k)))
      save_and_confirm(app, initial_balance, "Antrenament sters.");
  }
}

void terminal_ui::alerts_menu(const lifetracker& app, reminder_center& alerts) const {
  std::cout << "\n" << alerts;
  const std::vector<std::string> found = alerts.run_all(app);
  std::cout << "\n" << (found.empty() ? "✓ Nicio alerta. Totul e sub control!\n" : "Alerte active:\n");
  for (const std::string& msg : found) std::cout << "  " << ansi::fg_neon << "▍ " << ansi::fg_white << msg << "\n";

  std::cout << "\n[1] Adauga Regula  [2] Adapteaza la prognoza  [0] Inapoi: ";
  const int opt = read_option();
  if (opt == 1) {
    std::cout << "Tipuri de reguli: " << reminder_center::known_formats() << "\n";
    const std::string row = read_text("Regula noua (ex: deadline,5): ");
    try {
      if (alerts.add_from_settings(row)) {
        mgr.save_user_alerts(app.get_user(), alerts);
        std::cout << "✓ Regula adaugata!\n";
      } else {
        std::cout << "✕ Tip de regula necunoscut sau parametri lipsa.\n";
      }
    } catch (const invalid_value_error& e) {
      std::cout << "✕ " << e.what() << "\n";
    }
  } else if (opt == 2) {
    const int n = alerts.adapt_to_forecast(app, 3);
    if (n > 0) mgr.save_user_alerts(app.get_user(), alerts);
    std::cout << (n > 0 ? "Prognoza pe 3 luni e negativa: reguli de buget inasprite: " + std::to_string(n) : std::string{"Prognoza pe 3 luni e pozitiva, nu schimbam nimic."}) << "\n";
  }
  std::cout << "(" << alerts.size() << " reguli active)\n";
}
