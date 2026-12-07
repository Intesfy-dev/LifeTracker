#pragma once

#include <sstream>
#include <string>

// Parsarea comuna a unui rand: folosita si la citirea din fisiere (account_manager.cpp),
// si la citirea de la tastatura (terminal_ui.cpp). Fiecare obiect isi citeste campurile cu operator>>.
template<typename T>
bool parse_line(const std::string& line, T& item){
  std::istringstream row{line};
  return static_cast<bool>(row >> item);
}
