#ifndef STRING_MODIFIERS_HPP
#define STRING_MODIFIERS_HPP

#include <string>
using namespace std;

static inline string trim(const string& s){
    const char* whitespace = " \t\n\r";
    const auto start = s.find_first_not_of(whitespace);
    if (start == string::npos) return "";
    const auto end = s.find_last_not_of(whitespace);
    return s.substr(start, end - start + 1);
}

static inline string unquote(const string& s){
    if (s.size() >= 2 &&
       ((s.front() == '"' && s.back() == '"') ||
        (s.front() == '\'' && s.back() == '\''))) {
        return s.substr(1, s.size() - 2);
    }
    return s;
}

#endif