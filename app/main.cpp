#include <filesystem>
#include <iostream>

#include "account_manager.h"
#include "lt_exceptions.h"
#include "terminal_ui.h"

// Aplicatia porneste mereu in meniul interactiv; pentru teste se ruleaza cu input din fisier:
//   ./oop_main < tastatura.txt
int main() {
#ifdef LT_ROOT_DIR
    std::error_code ec;
    if (!std::filesystem::exists("data/user.txt", ec) && std::filesystem::exists(LT_ROOT_DIR, ec)) {
        std::filesystem::current_path(LT_ROOT_DIR, ec);
    }
#endif

    try {
        account_manager mgr{"data"};
        terminal_ui tui{mgr};
        return tui.run();
    } catch (const data_file_error& e) {
        std::cerr << e.what() << "\nVerifica folderul data/ (fisier: " << e.get_path() << ")\n";
    } catch (const lifetracker_error& e) {
        std::cerr << "Eroare: " << e.what() << "\n";
    }
    return 1;
}
