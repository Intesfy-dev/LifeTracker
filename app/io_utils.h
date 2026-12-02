#pragma once

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

// Template-urile trebuie sa stea in header (compilatorul are nevoie de corpul lor in fiecare .cpp care le foloseste).

template<typename T>
bool parse_line(const std::string& line, T& item){
  std::istringstream row{line};
  return static_cast<bool>(row >> item);
}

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
