#ifndef UTILS_CPP
#define UTILS_CPP
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <list>
#include <map>
#include <numeric>
#include <queue>
#include <set>
#include <sstream>
#include <stack>
#include <stdexcept>
#include <string>
#include <vector>
using namespace std;


const double MAX_LOT_QTY         = 10000.0;  
const double MAX_ORDER_QTY       = 5000.0;   
const double WAREHOUSE_CAPACITY  = 50000.0;  
const double LOW_STOCK_LIMIT     = 100.0;    
const double GST_RATE            = 5.0;      
const double FREE_DELIVERY_ABOVE = 1000.0;   
const int    PAYMENT_DUE_DAYS    = 30;
const double MAX_PRICE           = 100000.0;
const string DATA_DIR            = "data/";


class AppError : public runtime_error {
public:
    explicit AppError(const string& m) : runtime_error(m) {}
};
class ValidationError : public AppError { public: explicit ValidationError(const string& m) : AppError(m) {} };
class DuplicateError  : public AppError { public: explicit DuplicateError(const string& m)  : AppError(m) {} };
class NotFoundError   : public AppError { public: explicit NotFoundError(const string& m)   : AppError(m) {} };
class StockError      : public AppError { public: explicit StockError(const string& m)      : AppError(m) {} };
class FileError       : public AppError { public: explicit FileError(const string& m)       : AppError(m) {} };
struct EndOfInput {};   

class Report; 

inline string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}
inline bool isBlank(const string& s) { return trim(s).empty(); }
inline string toUpper(string s) { for (char& c : s) c = (char)toupper((unsigned char)c); return s; }
inline string toLower(string s) { for (char& c : s) c = (char)tolower((unsigned char)c); return s; }
inline bool containsIgnoreCase(const string& text, const string& part) {
    return toLower(text).find(toLower(part)) != string::npos;
}


inline double round2(double v) { return floor(v * 100.0 + 0.5) / 100.0; }
inline string money(double v, const string& cur = "Rs. ") {
    ostringstream o; o << cur << fixed << setprecision(2) << v; return o.str();
}
inline string money(int v) { return money(static_cast<double>(v)); }   
inline string qty(double v) { ostringstream o; o << fixed << setprecision(2) << v; return o.str(); }


typedef double (*ChargeFn)(double amount, double rate);
inline double percentCharge(double amount, double rate) { return amount * rate / 100.0; }
inline double flatCharge(double /*amount*/, double rate) { return rate; }
inline double noCharge(double, double) { return 0.0; }


inline bool isLeap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }
inline int daysInMonth(int y, int m) {
    static const int d[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return (m == 2 && isLeap(y)) ? 29 : d[m - 1];
}
inline bool isValidDate(const string& s) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') return false;
    for (int i : {0, 1, 2, 3, 5, 6, 8, 9})
        if (!isdigit((unsigned char)s[i])) return false;
    int y = stoi(s.substr(0, 4)), m = stoi(s.substr(5, 2)), d = stoi(s.substr(8, 2));
    return y >= 2000 && y <= 2100 && m >= 1 && m <= 12 && d >= 1 && d <= daysInMonth(y, m);
}
inline string today() {
    time_t t = time(nullptr);
    tm* lt = localtime(&t);
    char b[16];
    strftime(b, sizeof b, "%Y-%m-%d", lt);
    return b;
}
inline long dayNumber(const string& s) {   
    long y = stol(s.substr(0, 4)), m = stol(s.substr(5, 2)), d = stol(s.substr(8, 2));
    y -= m <= 2;
    long era = (y >= 0 ? y : y - 399) / 400;
    long yoe = y - era * 400;
    long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}
inline long daysBetween(const string& from, const string& to) { return dayNumber(to) - dayNumber(from); }


inline void requireText(const string& field, const string& v) {
    if (isBlank(v)) throw ValidationError(field + " is mandatory and cannot be blank.");
}
inline void requireId(const string& id) {
    requireText("ID", id);
    if (id.size() > 12) throw ValidationError("ID can have at most 12 characters.");
    for (char c : id)
        if (!isalnum((unsigned char)c)) throw ValidationError("ID may contain only letters and digits.");
}
inline void requireDate(const string& field, const string& d) {
    if (!isValidDate(d)) throw ValidationError(field + " '" + d + "' is not a valid date (use YYYY-MM-DD).");
}
inline void requireRange(const string& field, double v, double lo, double hi) {
    if (!(v >= lo && v <= hi))
        throw ValidationError(field + " must be between " + qty(lo) + " and " + qty(hi) + " (got " + qty(v) + ").");
}
inline bool isValidPhone(const string& p) {
    if (p.size() != 10) return false;
    return all_of(p.begin(), p.end(), [](char c) { return isdigit((unsigned char)c) != 0; });
}

inline int numericSuffix(const string& id, char prefix) {
    if (id.size() < 2 || id.size() > 7 || id[0] != prefix) return -1;
    for (size_t i = 1; i < id.size(); ++i)
        if (!isdigit((unsigned char)id[i])) return -1;
    return stoi(id.substr(1));
}
inline string makeId(char prefix, int seq) {
    ostringstream o; o << prefix << setw(3) << setfill('0') << seq; return o.str();
}


inline string readLine(const string& prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s)) throw EndOfInput();
    return trim(s);
}
inline int readInt(const string& prompt) {
    string s = readLine(prompt);
    try {
        size_t pos = 0;
        int v = stoi(s, &pos);
        if (pos != s.size()) throw invalid_argument("trailing");
        return v;
    } catch (const exception&) {   // std::invalid_argument / std::out_of_range
        throw ValidationError("'" + s + "' is not a valid whole number.");
    }
}
inline double readDouble(const string& prompt) {
    string s = readLine(prompt);
    try {
        size_t pos = 0;
        double v = stod(s, &pos);
        if (pos != s.size()) throw invalid_argument("trailing");
        return v;
    } catch (const exception&) {
        throw ValidationError("'" + s + "' is not a valid number.");
    }
}


inline void writeStr(ostream& o, const string& s) {
    uint32_t n = static_cast<uint32_t>(s.size());
    o.write(reinterpret_cast<const char*>(&n), sizeof n);
    o.write(s.data(), n);
}
inline string readStr(istream& i) {
    uint32_t n = 0;
    i.read(reinterpret_cast<char*>(&n), sizeof n);
    if (!i || n > 100000) throw FileError("Corrupt or truncated data file (string).");
    string s(n, '\0');
    if (n) i.read(&s[0], n);
    if (!i) throw FileError("Corrupt or truncated data file (string body).");
    return s;
}
template <typename T> void writePod(ostream& o, const T& v) {
    o.write(reinterpret_cast<const char*>(&v), sizeof(T));
}
template <typename T> T readPod(istream& i) {
    T v{};
    i.read(reinterpret_cast<char*>(&v), sizeof(T));
    if (!i) throw FileError("Corrupt or truncated data file (value).");
    return v;
}


template <typename T> class Repository {
    vector<T> items;
public:
    void add(const T& rec) {
        if (findById(rec.getId()))
            throw DuplicateError("ID '" + rec.getId() + "' already exists.");
        items.push_back(rec);
    }
    T* findById(const string& id) {
        for (auto it = items.begin(); it != items.end(); ++it)
            if (it->getId() == id) return &*it;
        return nullptr;
    }
    const T* findById(const string& id) const {
        for (auto it = items.begin(); it != items.end(); ++it)
            if (it->getId() == id) return &*it;
        return nullptr;
    }
    T& get(const string& id) {
        T* p = findById(id);
        if (!p) throw NotFoundError("No record found with ID '" + id + "'.");
        return *p;
    }
    vector<T>& all() { return items; }
    const vector<T>& all() const { return items; }
    size_t size() const { return items.size(); }
    bool empty() const { return items.empty(); }
    void clear() { items.clear(); }
};


template <typename T> string freshId(Repository<T>& repo) {
    string id;
    do { id = T::generateId(); } while (repo.findById(id));
    return id;
}


template <typename T> T maxOf(T a, T b) { return a > b ? a : b; }

template <typename T> void sortBy(vector<T>& v, bool (*cmp)(const T&, const T&)) {
    sort(v.begin(), v.end(), cmp);
}
template <typename T> vector<T> filterItems(const vector<T>& v, bool (*pred)(const T&)) {
    vector<T> out;
    for (const T& x : v) if (pred(x)) out.push_back(x);
    return out;
}
template <typename T> string describe(const T& v) { ostringstream o; o << v; return o.str(); }

template <> inline string describe<double>(const double& v) { return money(v); }

#endif