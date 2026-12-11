// Organic Farm Produce Trading & Inventory Management System

#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <string>
#include <vector>
#include <list>
#include <set>
#include <map>
#include <queue>
#include <stack>
#include <algorithm>
#include <numeric>
#include <stdexcept>
#include <ctime>
#include <cstdio>
#include <cstdlib>
#include <cmath>
using namespace std;


const double MAX_LOT = 10000;       
const double MAX_ORDER = 5000;       
const double WAREHOUSE = 50000;        
const double LOW_STOCK = 100;
const double GST = 5;                 
const double FREE_DELIVERY = 1000;
const double DELIVERY_FEE = 50;
const int DUE_DAYS = 30;
const double MAX_PRICE = 100000;
const unsigned int MAGIC = 0x4F524731;

void saveAllData();   

string trim(string s) {
    int a = 0, b = (int)s.size() - 1;
    while (a <= b && isspace((unsigned char)s[a])) a++;
    while (b >= a && isspace((unsigned char)s[b])) b--;
    return s.substr(a, b - a + 1);
}
string upper(string s) {
    for (int i = 0; i < (int)s.size(); i++) s[i] = toupper((unsigned char)s[i]);
    return s;
}
string lower(string s) {
    for (int i = 0; i < (int)s.size(); i++) s[i] = tolower((unsigned char)s[i]);
    return s;
}
bool contains(string text, string part) {
    return lower(text).find(lower(part)) != string::npos;
}

double round2(double v) { return floor(v * 100 + 0.5) / 100; }


string money(double v, string cur = "Rs. ") {
    ostringstream o;
    o << cur << fixed << setprecision(2) << v;
    return o.str();
}
string money(int v) { return money((double)v); }

string qty(double v) {
    ostringstream o;
    o << fixed << setprecision(2) << v;
    return o.str();
}

inline bool isLeap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

int daysInMonth(int y, int m) {
    int d[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m == 2 && isLeap(y)) return 29;
    return d[m - 1];
}

bool validDate(string s) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') return false;
    for (int i = 0; i < 10; i++) {
        if (i == 4 || i == 7) continue;
        if (!isdigit((unsigned char)s[i])) return false;
    }
    int y = atoi(s.substr(0, 4).c_str());
    int m = atoi(s.substr(5, 2).c_str());
    int d = atoi(s.substr(8, 2).c_str());
    if (y < 2000 || y > 2100 || m < 1 || m > 12) return false;
    return d >= 1 && d <= daysInMonth(y, m);
}

string today() {
    time_t t = time(NULL);
    tm* lt = localtime(&t);
    char buf[20];
    strftime(buf, sizeof(buf), "%Y-%m-%d", lt);
    return string(buf);
}


long dayNumber(string s) {
    long y = atol(s.substr(0, 4).c_str());
    long m = atol(s.substr(5, 2).c_str());
    long d = atol(s.substr(8, 2).c_str());
    if (m <= 2) y--;
    long era = (y >= 0 ? y : y - 399) / 400;
    long yoe = y - era * 400;
    long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}


void need(string field, string value) {
    if (trim(value) == "") throw runtime_error(field + " is mandatory and cannot be blank.");
}
void checkId(string id) {
    need("ID", id);
    if (id.size() > 12) throw runtime_error("ID can have at most 12 characters.");
    for (int i = 0; i < (int)id.size(); i++)
        if (!isalnum((unsigned char)id[i])) throw runtime_error("ID may contain only letters and digits.");
}
void checkDate(string field, string d) {
    if (!validDate(d)) throw runtime_error(field + " '" + d + "' is not a valid date (use YYYY-MM-DD).");
}
void checkRange(string field, double v, double lo, double hi) {
    if (!(v >= lo && v <= hi))
        throw runtime_error(field + " must be between " + qty(lo) + " and " + qty(hi) + " (got " + qty(v) + ").");
}
bool validPhone(string p) {
    if (p.size() != 10) return false;
    for (int i = 0; i < 10; i++)
        if (!isdigit((unsigned char)p[i])) return false;
    return true;
}


string makeId(char prefix, int n) {
    ostringstream o;
    o << prefix << setw(3) << setfill('0') << n;
    return o.str();
}
int idNumber(string id, char prefix) {
    if (id.size() < 2 || id.size() > 7 || id[0] != prefix) return -1;
    for (int i = 1; i < (int)id.size(); i++)
        if (!isdigit((unsigned char)id[i])) return -1;
    return atoi(id.substr(1).c_str());
}


string getText(string prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s)) {           
        cout << endl << "Input closed, saving data and exiting." << endl;
        saveAllData();
        exit(0);
    }
    return trim(s);
}
int getInt(string prompt) {
    string s = getText(prompt);
    try {
        size_t pos = 0;
        int v = stoi(s, &pos);          
        if (pos != s.size()) throw invalid_argument("extra");
        return v;
    } catch (exception& e) {
        throw runtime_error("'" + s + "' is not a valid whole number.");
    }
}
double getDouble(string prompt) {
    string s = getText(prompt);
    try {
        size_t pos = 0;
        double v = stod(s, &pos);
        if (pos != s.size()) throw invalid_argument("extra");
        return v;
    } catch (exception& e) {
        throw runtime_error("'" + s + "' is not a valid number.");
    }
}


void writeStr(ostream& o, string s) {
    unsigned int n = s.size();
    o.write((char*)&n, sizeof(n));
    o.write(s.c_str(), n);
}
string readStr(istream& in) {
    unsigned int n = 0;
    in.read((char*)&n, sizeof(n));
    if (!in || n > 100000) throw runtime_error("Data file is corrupt or incomplete.");
    string s(n, ' ');
    if (n > 0) in.read(&s[0], n);
    if (!in) throw runtime_error("Data file is corrupt or incomplete.");
    return s;
}
template <class T>
void writeVal(ostream& o, T v) {
    o.write((char*)&v, sizeof(T));
}
template <class T>
T readVal(istream& in) {
    T v;
    in.read((char*)&v, sizeof(T));
    if (!in) throw runtime_error("Data file is corrupt or incomplete.");
    return v;
}

template <class T>
T bigger(T a, T b) { return a > b ? a : b; }

template <class T>
void sortVec(vector<T>& v, bool (*cmp)(T&, T&)) {

    for (int i = 0; i < (int)v.size(); i++) {
        int best = i;
        for (int j = i + 1; j < (int)v.size(); j++)
            if (cmp(v[j], v[best])) best = j;
        if (best != i) swap(v[i], v[best]);
    }
}
template <class T>
vector<T> filterVec(vector<T>& v, bool (*test)(T&)) {
    vector<T> r;
    for (int i = 0; i < (int)v.size(); i++)
        if (test(v[i])) r.push_back(v[i]);
    return r;
}
template <class T>
string describe(T v) {
    ostringstream o;
    o << v;
    return o.str();
}
template <>
string describe<double>(double v) { return money(v); }   


template <class T>
class Table {
public:
    vector<T> data;
    T* find(string id) {
        for (int i = 0; i < (int)data.size(); i++)
            if (data[i].getId() == id) return &data[i];
        return NULL;
    }
    void add(T x) {
        if (find(x.getId()) != NULL) throw runtime_error("ID '" + x.getId() + "' already exists.");
        data.push_back(x);
    }
    T& get(string id) {
        T* p = find(id);
        if (p == NULL) throw runtime_error("No record found with ID '" + id + "'.");
        return *p;
    }
    int size() { return data.size(); }
    bool empty() { return data.empty(); }
};

template <class T>
string newId(Table<T>& t) {
    string id;
    do {
        id = T::generateId();
    } while (t.find(id) != NULL);
    return id;
}


typedef double (*ChargeFn)(double, double);
double percentCharge(double amount, double rate) { return amount * rate / 100; }
double flatCharge(double, double rate) { return rate; }
double noCharge(double, double) { return 0; }

class Report;   

// ============================================================
// CLASS 1 : Person (abstract base class)
// ============================================================
class Person {
protected:
    string id, name, phone, location;
    static int total;                   
    void check() {
        checkId(id);
        need("Name", name);
        if (!validPhone(phone)) throw runtime_error("Phone must be exactly 10 digits.");
        need("Location", location);
    }
public:
    Person() { total++; }
    Person(string i, string n, string p, string l) : id(i), name(trim(n)), phone(p), location(trim(l)) {
        check();
        total++;
    }
    Person(const Person& o) : id(o.id), name(o.name), phone(o.phone), location(o.location) { total++; }
    Person& operator=(const Person& o) {
        id = o.id; name = o.name; phone = o.phone; location = o.location;
        return *this;
    }
    virtual ~Person() { total--; }

    string getId() { return id; }
    string getName() { return name; }
    string getPhone() { return phone; }
    string getLocation() { return location; }

    Person& setName(string n) { need("Name", n); name = trim(n); return *this; }
    Person& setPhone(string p) {
        if (!validPhone(p)) throw runtime_error("Phone must be exactly 10 digits.");
        phone = p;
        return *this;
    }
    Person& setLocation(string l) { need("Location", l); location = trim(l); return *this; }

    virtual string role() = 0;          
    virtual double discountRate() = 0;
    virtual void display(ostream& out = cout) {
        out << left << setw(7) << role() << "| " << setw(7) << id << "| " << setw(20) << name
            << "| " << phone << " | " << location;
    }
    virtual void save(ostream& o) {
        writeStr(o, id); writeStr(o, name); writeStr(o, phone); writeStr(o, location);
    }
    virtual void load(istream& in) {
        id = readStr(in); name = readStr(in); phone = readStr(in); location = readStr(in);
    }
    bool operator<(Person& other) { return lower(name) < lower(other.name); }
    static int getTotal() { return total; }
};
int Person::total = 0;

// ============================================================
// CLASS 2 : Farmer
// ============================================================
class Farmer : public Person {
    string certRef;
    static int nextNo;
public:
    Farmer() {}
    Farmer(string i, string n, string p, string l, string cert) : Person(i, n, p, l), certRef(trim(cert)) {
        need("Organic certification reference", certRef);
    }
    string getCert() { return certRef; }
    Farmer& setCert(string c) { need("Organic certification reference", c); certRef = trim(c); return *this; }

    string role() { return "Farmer"; }
    double discountRate() { return 0; }
    void display(ostream& out = cout) {
        Person::display(out);
        out << " | Cert: " << certRef << endl;
    }
    void save(ostream& o) { Person::save(o); writeStr(o, certRef); }
    void load(istream& in) { Person::load(in); certRef = readStr(in); }

    static string generateId() { return makeId('F', nextNo++); }
    static void syncSeq(string id) {
        int n = idNumber(id, 'F');
        if (n >= nextNo) nextNo = n + 1;
    }
};
int Farmer::nextNo = 1;

// ============================================================
// CLASS 3 : Buyer
// ============================================================
class Buyer : public Person {
    string type;                
    static int nextNo;
    static string fixType(string t) {
        string kinds[3] = {"Retail", "Wholesale", "Restaurant"};
        for (int i = 0; i < 3; i++)
            if (lower(trim(t)) == lower(kinds[i])) return kinds[i];
        throw runtime_error("Buyer type must be Retail, Wholesale or Restaurant.");
    }
public:
    Buyer() : type("Retail") {}
    Buyer(string i, string n, string p, string addr, string t) : Person(i, n, p, addr), type(fixType(t)) {}
    string getType() { return type; }
    Buyer& setType(string t) { type = fixType(t); return *this; }

    string role() { return "Buyer"; }
    double discountRate() {
        if (type == "Wholesale") return 5;
        if (type == "Restaurant") return 3;
        return 0;
    }
    void display(ostream& out = cout) {
        Person::display(out);
        out << " | Type: " << type << " (discount " << discountRate() << "%)" << endl;
    }
    void save(ostream& o) { Person::save(o); writeStr(o, type); }
    void load(istream& in) { Person::load(in); type = readStr(in); }

    static string generateId() { return makeId('B', nextNo++); }
    static void syncSeq(string id) {
        int n = idNumber(id, 'B');
        if (n >= nextNo) nextNo = n + 1;
    }
};
int Buyer::nextNo = 1;

// ============================================================
// CLASS 4 : Produce (catalogue)
// ============================================================
class Produce {
    string id, cropName, certRef;
    char grade;
    string unit, harvestDate;
    double price;
    static int nextNo;

    static string fixUnit(string u) {
        string units[4] = {"kg", "dozen", "bunch", "litre"};
        for (int i = 0; i < 4; i++)
            if (lower(trim(u)) == units[i]) return units[i];
        throw runtime_error("Unit must be one of: kg, dozen, bunch, litre.");
    }
    static char fixGrade(char g) {
        g = toupper(g);
        if (g != 'A' && g != 'B' && g != 'C') throw runtime_error("Grade must be A, B or C.");
        return g;
    }
    static void checkHarvest(string d) {
        checkDate("Harvest date", d);
        if (d > today()) throw runtime_error("Harvest date cannot be in the future.");
    }
public:
    Produce() : grade('A'), unit("kg"), price(0) {}
    Produce(string i, string crop, string cert, char g, string u, string harvest, double p)
        : id(i), cropName(trim(crop)), certRef(trim(cert)), grade('A'), harvestDate(harvest), price(p) {
        checkId(id);
        need("Crop name", cropName);
        need("Certification reference", certRef);
        grade = fixGrade(g);
        unit = fixUnit(u);
        checkHarvest(harvestDate);
        checkRange("Price", price, 0.01, MAX_PRICE);
    }
    string getId() { return id; }
    string getCrop() { return cropName; }
    string getCert() { return certRef; }
    char getGrade() { return grade; }
    string getUnit() { return unit; }
    string getHarvest() { return harvestDate; }
    double getPrice() { return price; }

    Produce& setCrop(string c) { need("Crop name", c); cropName = trim(c); return *this; }
    Produce& setCert(string c) { need("Certification reference", c); certRef = trim(c); return *this; }
    Produce& setGrade(char g) { grade = fixGrade(g); return *this; }
    Produce& setUnit(string u) { unit = fixUnit(u); return *this; }
    Produce& setHarvest(string d) { checkHarvest(d); harvestDate = d; return *this; }
    Produce& setPrice(double p) { checkRange("Price", p, 0.01, MAX_PRICE); price = p; return *this; }

    bool operator==(Produce& o) { return id == o.id; }

    void display(ostream& out = cout) {
        out << left << setw(7) << id << "| " << setw(16) << cropName << "| Grade " << grade
            << " | " << setw(6) << unit << "| Harvest " << harvestDate << " | " << setw(10) << money(price)
            << "| Cert: " << certRef << endl;
    }
    void save(ostream& o) {
        writeStr(o, id); writeStr(o, cropName); writeStr(o, certRef);
        writeVal<char>(o, grade); writeStr(o, unit); writeStr(o, harvestDate); writeVal<double>(o, price);
    }
    void load(istream& in) {
        id = readStr(in); cropName = readStr(in); certRef = readStr(in);
        grade = readVal<char>(in); unit = readStr(in); harvestDate = readStr(in); price = readVal<double>(in);
    }
    static string generateId() { return makeId('P', nextNo++); }
    static void syncSeq(string id) {
        int n = idNumber(id, 'P');
        if (n >= nextNo) nextNo = n + 1;
    }
};
int Produce::nextNo = 1;

// ============================================================
// CLASS 5 : Lot (inventory)
// harvested = available + reserved + sold
// ============================================================
class Lot {
    string id, produceId, farmerId, lotDate;
    double harvested, available, reserved, sold;
    static int nextNo;
    friend class Report;
    friend ostream& operator<<(ostream& out, Lot& l);
public:
    Lot() : harvested(0), available(0), reserved(0), sold(0) {}
    Lot(string i, string prod, string farmer, string date, double q)
        : id(i), produceId(prod), farmerId(farmer), lotDate(date), harvested(q), available(q), reserved(0), sold(0) {
        checkId(id);
        need("Produce ID", produceId);
        need("Farmer ID", farmerId);
        checkDate("Lot date", lotDate);
        checkRange("Harvested quantity", q, 0.01, MAX_LOT);
    }
    string getId() { return id; }
    string getProduceId() { return produceId; }
    string getFarmerId() { return farmerId; }
    string getDate() { return lotDate; }
    double getHarvested() { return harvested; }
    double getAvailable() { return available; }
    double getReserved() { return reserved; }
    double getSold() { return sold; }

    void addHarvest(double q) {
        checkRange("Quantity", q, 0.01, MAX_LOT);
        if (harvested + q > MAX_LOT + 0.000001)
            throw runtime_error("Lot capacity exceeded: a lot can hold at most " + qty(MAX_LOT) +
                                " (currently " + qty(harvested) + ").");
        harvested += q;
        available += q;
    }
    Lot& operator+=(double q) { addHarvest(q); return *this; }
    bool operator<(Lot& o) { return available < o.available; }

    void reserve(double q) {          
        checkRange("Quantity", q, 0.01, MAX_ORDER);
        if (q > available + 0.000001)
            throw runtime_error("Lot " + id + " has only " + qty(available) + " available; requested " + qty(q) + ".");
        available -= q;
        reserved += q;
    }
    void release(double q) {          
        if (q > reserved + 0.000001) throw runtime_error("Cannot release more than reserved in lot " + id + ".");
        reserved -= q;
        available += q;
    }
    void commitSale(double q) {       
        if (q > reserved + 0.000001) throw runtime_error("Cannot sell more than reserved in lot " + id + ".");
        reserved -= q;
        sold += q;
    }
    void writeOff(double q) {         
        checkRange("Write-off quantity", q, 0.01, MAX_LOT);
        if (q > available + 0.000001) throw runtime_error("Only " + qty(available) + " available to write off in lot " + id + ".");
        available -= q;
        harvested -= q;
    }
    bool isConsistent() {
        return fabs(harvested - (available + reserved + sold)) < 0.001 && available > -0.001 && reserved > -0.001 && sold > -0.001;
    }

    void save(ostream& o) {
        writeStr(o, id); writeStr(o, produceId); writeStr(o, farmerId); writeStr(o, lotDate);
        writeVal<double>(o, harvested); writeVal<double>(o, available);
        writeVal<double>(o, reserved); writeVal<double>(o, sold);
    }
    void load(istream& in) {
        id = readStr(in); produceId = readStr(in); farmerId = readStr(in); lotDate = readStr(in);
        harvested = readVal<double>(in); available = readVal<double>(in);
        reserved = readVal<double>(in); sold = readVal<double>(in);
    }
    static string generateId() { return makeId('L', nextNo++); }
    static void syncSeq(string id) {
        int n = idNumber(id, 'L');
        if (n >= nextNo) nextNo = n + 1;
    }
};
int Lot::nextNo = 1;

ostream& operator<<(ostream& out, Lot& l) {
    out << left << setw(7) << l.id << "| Prod " << setw(6) << l.produceId << "| Farmer " << setw(6) << l.farmerId
        << "| " << l.lotDate << " | Harv " << right << setw(9) << qty(l.harvested)
        << " | Avail " << setw(9) << qty(l.available) << " | Resv " << setw(9) << qty(l.reserved)
        << " | Sold " << setw(9) << qty(l.sold) << left;
    return out;
}

// ============================================================
// CLASS 6 : Order (items stored in a dynamic array)
// ============================================================
enum OrderStatus { PENDING, CONFIRMED, DISPATCHED, DELIVERED, CANCELLED };
const char* STATUS_NAME[5] = {"PENDING", "CONFIRMED", "DISPATCHED", "DELIVERED", "CANCELLED"};

struct OrderItem {
    string lotId, produceId;
    double qty, unitPrice;
    OrderItem() : qty(0), unitPrice(0) {}
    OrderItem(string l, string p, double q, double pr) : lotId(l), produceId(p), qty(q), unitPrice(pr) {}
    double amount() { return qty * unitPrice; }
};

class Order {
    string id, buyerId, orderDate;
    OrderStatus status;
    OrderItem* items;
    int count, capacity;
    static int nextNo;
    static const bool allowed[5][5];     

    void append(OrderItem it) {
        if (count == capacity) {          
            int newCap = (capacity == 0) ? 2 : capacity * 2;
            OrderItem* bigger = new OrderItem[newCap];
            for (int i = 0; i < count; i++) *(bigger + i) = *(items + i);
            delete[] items;
            items = bigger;
            capacity = newCap;
        }
        *(items + count) = it;
        count++;
    }
    
    double sumFrom(int idx) {
        if (idx >= count) return 0;
        return (items + idx)->amount() + sumFrom(idx + 1);
    }
    friend ostream& operator<<(ostream& out, Order& o);
public:
    Order() : status(PENDING), items(NULL), count(0), capacity(0) {}
    Order(string i, string buyer, string date) : id(i), buyerId(buyer), orderDate(date), status(PENDING), items(NULL), count(0), capacity(0) {
        checkId(id);
        need("Buyer ID", buyerId);
        checkDate("Order date", orderDate);
    }
    
    Order(const Order& o) : id(o.id), buyerId(o.buyerId), orderDate(o.orderDate), status(o.status), items(NULL), count(0), capacity(0) {
        for (int i = 0; i < o.count; i++) append(*(o.items + i));
    }
    Order& operator=(const Order& o) {
        if (this == &o) return *this;
        delete[] items;
        items = NULL; count = 0; capacity = 0;
        id = o.id; buyerId = o.buyerId; orderDate = o.orderDate; status = o.status;
        for (int i = 0; i < o.count; i++) append(*(o.items + i));
        return *this;
    }
    ~Order() { delete[] items; }

    string getId() { return id; }
    void setId(string v) { checkId(v); id = v; }
    string getBuyerId() { return buyerId; }
    string getDate() { return orderDate; }
    OrderStatus getStatus() { return status; }
    string statusName() { return STATUS_NAME[status]; }
    int itemCount() { return count; }
    OrderItem& item(int i) {
        if (i < 0 || i >= count) throw out_of_range("order item index out of range");
        return *(items + i);
    }
    double total() { return round2(sumFrom(0)); }

    void addItem(OrderItem it) {
        checkRange("Order quantity", it.qty, 0.01, MAX_ORDER);
        for (int i = 0; i < count; i++) {
            OrderItem* p = items + i;
            if (p->lotId == it.lotId) { p->qty += it.qty; return; }    // same lot twice, so merge
        }
        append(it);
    }
    Order& operator+=(OrderItem it) { addItem(it); return *this; }

    bool canMoveTo(OrderStatus s) { return allowed[status][s]; }
    void changeStatus(OrderStatus s) {
        if (!canMoveTo(s))
            throw runtime_error(string("Invalid status change: ") + STATUS_NAME[status] + " -> " + STATUS_NAME[s] + ".");
        status = s;
    }

    void save(ostream& o) {
        writeStr(o, id); writeStr(o, buyerId); writeStr(o, orderDate);
        writeVal<int>(o, (int)status);
        writeVal<int>(o, count);
        for (int i = 0; i < count; i++) {
            OrderItem* p = items + i;
            writeStr(o, p->lotId); writeStr(o, p->produceId);
            writeVal<double>(o, p->qty); writeVal<double>(o, p->unitPrice);
        }
    }
    void load(istream& in) {
        id = readStr(in); buyerId = readStr(in); orderDate = readStr(in);
        int st = readVal<int>(in);
        if (st < 0 || st > 4) throw runtime_error("Corrupt order status in data file.");
        status = (OrderStatus)st;
        int n = readVal<int>(in);
        if (n < 0 || n > 10000) throw runtime_error("Corrupt item count in data file.");
        delete[] items;
        items = NULL; count = 0; capacity = 0;
        for (int i = 0; i < n; i++) {
            OrderItem it;
            it.lotId = readStr(in); it.produceId = readStr(in);
            it.qty = readVal<double>(in); it.unitPrice = readVal<double>(in);
            append(it);
        }
    }
    static string generateId() { return makeId('O', nextNo++); }
    static void syncSeq(string id) {
        int n = idNumber(id, 'O');
        if (n >= nextNo) nextNo = n + 1;
    }
};
int Order::nextNo = 1;
//                                 PEND   CONF   DISP   DELIV  CANC
const bool Order::allowed[5][5] = {{false, true,  false, false, true},     // from PENDING
                                   {false, false, true,  false, false},    // from CONFIRMED
                                   {false, false, false, true,  false},    // from DISPATCHED
                                   {false, false, false, false, false},    // from DELIVERED
                                   {false, false, false, false, false}};   // from CANCELLED

ostream& operator<<(ostream& out, Order& o) {
    out << left << setw(7) << o.id << "| Buyer " << setw(6) << o.buyerId << "| " << o.orderDate
        << " | " << setw(10) << o.statusName() << "| Total " << money(o.total()) << endl;
    for (int i = 0; i < o.count; i++) {
        OrderItem* p = o.items + i;
        out << "        - Lot " << p->lotId << " (" << p->produceId << ")  qty " << qty(p->qty)
            << " x " << money(p->unitPrice) << " = " << money(p->amount()) << endl;
    }
    return out;
}

// ============================================================
// CLASS 7 : Invoice (bill, payments, dispatch details)
// ============================================================
struct Payment {
    string date;
    double amount;
    string mode;
};

class Invoice {
    string id, orderId, buyerId, invoiceDate;
    double subtotal, discount, tax, fee, total, paid;
    list<Payment> payments;
    string vehicleNo, deliveryAddress, dispatchDate, deliveredDate;
    static int nextNo;
    friend class Report;

    static string fixMode(string m) {
        string modes[3] = {"Cash", "UPI", "Bank"};
        for (int i = 0; i < 3; i++)
            if (lower(trim(m)) == lower(modes[i])) return modes[i];
        throw runtime_error("Payment mode must be Cash, UPI or Bank.");
    }
public:
    Invoice() : subtotal(0), discount(0), tax(0), fee(0), total(0), paid(0) {}
    Invoice(string i, string order, string buyer, string date, double sub, double discountRate)
        : id(i), orderId(order), buyerId(buyer), invoiceDate(date), subtotal(round2(sub)), discount(0), tax(0), fee(0), total(0), paid(0) {
        checkId(id);
        checkDate("Invoice date", invoiceDate);
        checkRange("Subtotal", subtotal, 0.01, 100000000);
        // the calculation is picked through function pointers
        ChargeFn discountFn = (discountRate > 0) ? percentCharge : noCharge;
        ChargeFn feeFn = (subtotal >= FREE_DELIVERY) ? noCharge : flatCharge;
        discount = round2(discountFn(subtotal, discountRate));
        double taxable = subtotal - discount;
        tax = round2(percentCharge(taxable, GST));
        fee = round2(feeFn(subtotal, DELIVERY_FEE));
        total = round2(taxable + tax + fee);
    }
    string getId() { return id; }
    string getOrderId() { return orderId; }
    string getBuyerId() { return buyerId; }
    string getDate() { return invoiceDate; }
    double getTotal() { return total; }
    double getPaid() { return paid; }
    double balance() { return round2(total - paid); }

    string payStatus() {
        if (balance() <= 0) return "PAID";
        if (paid > 0) return "PARTIAL";
        return "UNPAID";
    }
    bool isOverdue(string asOf) {
        return balance() > 0 && dayNumber(asOf) - dayNumber(invoiceDate) > DUE_DAYS;
    }

    void recordPayment(string date, double amount, string mode) {
        checkDate("Payment date", date);
        string m = fixMode(mode);
        if (balance() <= 0) throw runtime_error("Invoice " + id + " is already fully paid.");
        checkRange("Payment amount", amount, 0.01, 100000000);
        if (amount > balance() + 0.000001)
            throw runtime_error("Payment " + money(amount) + " exceeds outstanding balance " + money(balance()) + ".");
        Payment p;
        p.date = date;
        p.amount = round2(amount);
        p.mode = m;
        payments.push_back(p);
        paid = round2(paid + amount);
    }
    Invoice& operator+=(Payment p) { recordPayment(p.date, p.amount, p.mode); return *this; }

    void setDispatch(string vehicle, string address, string date) {
        need("Vehicle number", vehicle);
        need("Delivery address", address);
        checkDate("Dispatch date", date);
        vehicleNo = trim(vehicle);
        deliveryAddress = trim(address);
        dispatchDate = date;
    }
    void markDelivered(string date) {
        checkDate("Delivery date", date);
        if (dispatchDate == "") throw runtime_error("Cannot deliver an order that was not dispatched.");
        deliveredDate = date;
    }

    void display(ostream& out = cout) {
        out << left << setw(7) << id << "| Order " << setw(6) << orderId << "| Buyer " << setw(6) << buyerId
            << "| " << invoiceDate << " | Total " << setw(12) << money(total) << "| Paid " << setw(12) << money(paid)
            << "| Due " << setw(12) << money(balance()) << "| " << payStatus() << endl;
    }
    void displayFull(Order& ord, string buyerName, ostream& out = cout) {
        out << "-------------------------------------------------------------" << endl;
        out << " INVOICE " << id << "          Date: " << invoiceDate << endl;
        out << " Order: " << orderId << "   Buyer: " << buyerId << " (" << buyerName << ")" << endl;
        out << "-------------------------------------------------------------" << endl;
        for (int i = 0; i < ord.itemCount(); i++) {
            OrderItem& it = ord.item(i);
            out << "  Lot " << it.lotId << " (" << it.produceId << ")  " << qty(it.qty) << " x "
                << money(it.unitPrice) << " = " << money(it.amount()) << endl;
        }
        out << "-------------------------------------------------------------" << endl;
        out << "  Subtotal        : " << money(subtotal) << endl;
        out << "  Discount        : -" << money(discount) << endl;
        out << "  GST (" << GST << "%)        : " << money(tax) << endl;
        out << "  Delivery fee    : " << money(fee) << endl;
        out << "  TOTAL           : " << money(total) << endl;
        out << "  Paid            : " << money(paid) << endl;
        out << "  Outstanding     : " << money(balance()) << "   [" << payStatus() << "]" << endl;
        for (list<Payment>::iterator it = payments.begin(); it != payments.end(); ++it)
            out << "    payment " << it->date << "  " << money(it->amount) << "  (" << it->mode << ")" << endl;
        if (dispatchDate != "")
            out << "  Dispatched      : " << dispatchDate << " by vehicle " << vehicleNo << " to " << deliveryAddress << endl;
        if (deliveredDate != "") out << "  Delivered       : " << deliveredDate << endl;
        out << "-------------------------------------------------------------" << endl;
    }
    // writes the invoice into a text file
    void exportText(string path, Order& ord, string buyerName) {
        ofstream f(path.c_str());
        if (!f) throw runtime_error("Cannot create file '" + path + "'.");
        displayFull(ord, buyerName, f);
        if (!f) throw runtime_error("Error while writing '" + path + "'.");
    }

    void save(ostream& o) {
        writeStr(o, id); writeStr(o, orderId); writeStr(o, buyerId); writeStr(o, invoiceDate);
        writeVal<double>(o, subtotal); writeVal<double>(o, discount); writeVal<double>(o, tax);
        writeVal<double>(o, fee); writeVal<double>(o, total); writeVal<double>(o, paid);
        writeVal<int>(o, (int)payments.size());
        for (list<Payment>::iterator it = payments.begin(); it != payments.end(); ++it) {
            writeStr(o, it->date); writeVal<double>(o, it->amount); writeStr(o, it->mode);
        }
        writeStr(o, vehicleNo); writeStr(o, deliveryAddress); writeStr(o, dispatchDate); writeStr(o, deliveredDate);
    }
    void load(istream& in) {
        id = readStr(in); orderId = readStr(in); buyerId = readStr(in); invoiceDate = readStr(in);
        subtotal = readVal<double>(in); discount = readVal<double>(in); tax = readVal<double>(in);
        fee = readVal<double>(in); total = readVal<double>(in); paid = readVal<double>(in);
        int n = readVal<int>(in);
        if (n < 0 || n > 100000) throw runtime_error("Corrupt payment count in data file.");
        payments.clear();
        for (int i = 0; i < n; i++) {
            Payment p;
            p.date = readStr(in); p.amount = readVal<double>(in); p.mode = readStr(in);
            payments.push_back(p);
        }
        vehicleNo = readStr(in); deliveryAddress = readStr(in); dispatchDate = readStr(in); deliveredDate = readStr(in);
    }
    static string generateId() { return makeId('I', nextNo++); }
    static void syncSeq(string id) {
        int n = idNumber(id, 'I');
        if (n >= nextNo) nextNo = n + 1;
    }
};
int Invoice::nextNo = 1;


// all the data of the program (global tables)

Table<Farmer> farmers;
Table<Buyer> buyers;
Table<Produce> produces;
Table<Lot> lots;
Table<Order> orders;
Table<Invoice> invoices;
queue<string> pendingQueue;      
stack<string> history;         

void note(string msg) {
    history.push(msg);
    ofstream log("activity.log", ios::app);
    if (log) log << today() << "  " << msg << endl;
}


Person* findPerson(string id) {
    Farmer* f = farmers.find(id);
    if (f != NULL) return f;
    Buyer* b = buyers.find(id);
    if (b != NULL) return b;
    return NULL;
}
vector<Person*> allPeople() {
    vector<Person*> v;
    for (int i = 0; i < farmers.size(); i++) v.push_back(&farmers.data[i]);
    for (int i = 0; i < buyers.size(); i++) v.push_back(&buyers.data[i]);
    return v;
}


double storedFrom(int i) {
    if (i >= lots.size()) return 0;
    return lots.data[i].getAvailable() + lots.data[i].getReserved() + storedFrom(i + 1);
}

void addLot(Lot lot) {
    if (farmers.find(lot.getFarmerId()) == NULL)
        throw runtime_error("Farmer '" + lot.getFarmerId() + "' is not registered.");
    if (produces.find(lot.getProduceId()) == NULL)
        throw runtime_error("Produce '" + lot.getProduceId() + "' is not in the catalogue.");
    if (storedFrom(0) + lot.getHarvested() > WAREHOUSE + 0.000001)
        throw runtime_error("Warehouse capacity " + qty(WAREHOUSE) + " would be exceeded (currently stored " + qty(storedFrom(0)) + ").");
    lots.add(lot);
}

bool lotBad(Lot& l) { return !l.isConsistent(); }

Invoice* invoiceForOrder(string orderId) {
    for (int i = 0; i < invoices.size(); i++)
        if (invoices.data[i].getOrderId() == orderId) return &invoices.data[i];
    return NULL;
}


string placeOrder(string buyerId, string date, vector<string>& lotIds, vector<double>& quantities) {
    if (buyers.find(buyerId) == NULL) throw runtime_error("Buyer '" + buyerId + "' is not registered.");
    checkDate("Order date", date);
    if (lotIds.empty()) throw runtime_error("An order needs at least one item.");

    Order ord("TEMP", buyerId, date);
    vector<Lot*> heldLots;
    vector<double> heldQty;
    try {
        for (int i = 0; i < (int)lotIds.size(); i++) {
            Lot* lot = lots.find(lotIds[i]);
            if (lot == NULL) throw runtime_error("Lot '" + lotIds[i] + "' does not exist.");
            Produce* pr = produces.find(lot->getProduceId());
            if (pr == NULL) throw runtime_error("Produce '" + lot->getProduceId() + "' is missing from the catalogue.");
            checkRange("Order quantity", quantities[i], 0.01, MAX_ORDER);
            lot->reserve(quantities[i]);
            heldLots.push_back(lot);
            heldQty.push_back(quantities[i]);
            ord += OrderItem(lot->getId(), pr->getId(), quantities[i], pr->getPrice());
        }
    } catch (exception& e) {
    
        for (int i = 0; i < (int)heldLots.size(); i++) heldLots[i]->release(heldQty[i]);
        note(string("Order rejected, stock restored: ") + e.what());
        throw;
    }
    ord.setId(newId(orders));
    string id = ord.getId();
    orders.add(ord);
    pendingQueue.push(id);
    note("Order placed " + id + " for buyer " + buyerId);
    return id;
}

string confirmOrder(string orderId, string date) {
    Order& o = orders.get(orderId);
    Buyer& b = buyers.get(o.getBuyerId());
    checkDate("Invoice date", date);
    o.changeStatus(CONFIRMED);
    string invId = newId(invoices);
    invoices.add(Invoice(invId, o.getId(), b.getId(), date, o.total(), b.discountRate()));
    note("Order " + orderId + " confirmed, invoice " + invId);
    return invId;
}

int processQueue(string date) {
    int done = 0;
    while (!pendingQueue.empty()) {
        string id = pendingQueue.front();
        pendingQueue.pop();
        Order* o = orders.find(id);
        if (o != NULL && o->getStatus() == PENDING) {
            string inv = confirmOrder(id, date);
            cout << "  Processed order " << id << " -> invoice " << inv << endl;
            done++;
        }
    }
    return done;
}

void cancelOrder(string orderId) {
    Order& o = orders.get(orderId);
    if (o.getStatus() != PENDING)
        throw runtime_error("Only PENDING orders can be cancelled (order " + orderId + " is " + o.statusName() + ").");
    o.changeStatus(CANCELLED);
    for (int i = 0; i < o.itemCount(); i++) {
        OrderItem& it = o.item(i);
        Lot* l = lots.find(it.lotId);
        if (l != NULL) l->release(it.qty);      
    }
    note("Order " + orderId + " cancelled, stock restored");
}

void dispatchOrder(string orderId, string vehicle, string address, string date) {
    Order& o = orders.get(orderId);
    Invoice* inv = invoiceForOrder(orderId);
    if (!o.canMoveTo(DISPATCHED) || inv == NULL)
        throw runtime_error("Only CONFIRMED orders can be dispatched (order " + orderId + " is " + o.statusName() + ").");
    inv->setDispatch(vehicle, address, date);   
    o.changeStatus(DISPATCHED);
    for (int i = 0; i < o.itemCount(); i++) {
        OrderItem& it = o.item(i);
        lots.get(it.lotId).commitSale(it.qty);  
    }
    note("Order " + orderId + " dispatched");
}

void deliverOrder(string orderId, string date) {
    Order& o = orders.get(orderId);
    Invoice* inv = invoiceForOrder(orderId);
    if (!o.canMoveTo(DELIVERED) || inv == NULL)
        throw runtime_error("Only DISPATCHED orders can be delivered (order " + orderId + " is " + o.statusName() + ").");
    inv->markDelivered(date);
    o.changeStatus(DELIVERED);
    note("Order " + orderId + " delivered");
}

void makePayment(string invoiceId, string date, double amount, string mode) {
    Invoice& inv = invoices.get(invoiceId);
    inv.recordPayment(date, amount, mode);
    note("Payment " + money(amount) + " on " + invoiceId);
}


void rebuildQueue() {
    while (!pendingQueue.empty()) pendingQueue.pop();
    vector<Order*> pend;
    for (int i = 0; i < orders.size(); i++)
        if (orders.data[i].getStatus() == PENDING) pend.push_back(&orders.data[i]);
    for (int i = 0; i < (int)pend.size(); i++)
        for (int j = i + 1; j < (int)pend.size(); j++) {
            bool swapIt = pend[j]->getDate() < pend[i]->getDate() ||
                          (pend[j]->getDate() == pend[i]->getDate() && pend[j]->getId() < pend[i]->getId());
            if (swapIt) swap(pend[i], pend[j]);
        }
    for (int i = 0; i < (int)pend.size(); i++) pendingQueue.push(pend[i]->getId());
}

// ============================================================
// CLASS 8 : Report
// ============================================================
class Report {
public:
    
    static bool byProduceName(Produce& a, Produce& b) { return lower(a.getCrop()) < lower(b.getCrop()); }
    static bool byProducePrice(Produce& a, Produce& b) { return a.getPrice() < b.getPrice(); }
    static bool byProduceHarvest(Produce& a, Produce& b) { return a.getHarvest() < b.getHarvest(); }
    static bool byLotId(Lot& a, Lot& b) { return a.getId() < b.getId(); }
    static bool byLotAvailable(Lot& a, Lot& b) { return b < a; }      
    static bool byLotHarvested(Lot& a, Lot& b) { return a.getHarvested() > b.getHarvested(); }
    static bool isLowStock(Lot& l) { return l.getAvailable() > 0 && l.getAvailable() < LOW_STOCK; }
    static bool isOutOfStock(Lot& l) { return l.getAvailable() <= 0; }
    static bool isPending(Order& o) { return o.getStatus() == PENDING; }
    static bool invoiceLess(Invoice& a, Invoice& b) { return a.total < b.total; }

    static void stock(ostream& out) {
        out << endl << "=========================== STOCK REPORT ===========================" << endl;
        if (lots.empty()) { out << "  No matching records found." << endl; return; }
        double grid[3][4] = {{0}};            
        double largest = 0;
        for (int i = 0; i < lots.size(); i++) {
            Lot& l = lots.data[i];
            out << l << endl;
            largest = bigger(largest, l.harvested);
            Produce* p = produces.find(l.produceId);
            if (p == NULL) continue;
            int g = p->getGrade() - 'A';
            grid[g][0] += l.harvested;
            grid[g][1] += l.available;
            grid[g][2] += l.reserved;
            grid[g][3] += l.sold;
        }
        out << "-----------------------------------------------------------------------------------------" << endl;
        out << "Grade-wise totals:" << endl;
        out << "  Grade |  Harvested |  Available |   Reserved |       Sold" << endl;
        for (int g = 0; g < 3; g++) {
            out << "    " << (char)('A' + g) << "   ";
            for (int c = 0; c < 4; c++) out << "| " << right << setw(10) << qty(grid[g][c]) << " ";
            out << left << endl;
        }
        out << "Largest lot harvest: " << qty(largest) << "   Warehouse in use: " << qty(storedFrom(0))
            << " / " << qty(WAREHOUSE) << endl;
    }

    static void sales(string from, string to, ostream& out) {
        out << endl << "================ SALES REPORT " << from << " to " << to << " ================" << endl;
        vector<Invoice*> sel;
        for (int i = 0; i < invoices.size(); i++)
            if (invoices.data[i].invoiceDate >= from && invoices.data[i].invoiceDate <= to) sel.push_back(&invoices.data[i]);
        if (sel.empty()) { out << "  No matching records found." << endl; return; }
        for (int i = 0; i < (int)sel.size(); i++)             
            for (int j = i + 1; j < (int)sel.size(); j++)
                if (sel[j]->invoiceDate < sel[i]->invoiceDate) swap(sel[i], sel[j]);

        map<string, pair<double, double> > perCrop;          
        double totalBilled = 0;
        for (int i = 0; i < (int)sel.size(); i++) {
            sel[i]->display(out);
            totalBilled += sel[i]->total;
            Order* o = orders.find(sel[i]->orderId);
            if (o == NULL) continue;
            for (int k = 0; k < o->itemCount(); k++) {
                OrderItem& it = o->item(k);
                Produce* p = produces.find(it.produceId);
                string crop = (p != NULL) ? p->getCrop() : it.produceId;
                perCrop[crop].first += it.qty;
                perCrop[crop].second += it.amount();
            }
        }
        out << "-----------------------------------------------------------------------------------------" << endl;
        out << "Crop-wise sales (before discount/tax):" << endl;
        for (map<string, pair<double, double> >::iterator it = perCrop.begin(); it != perCrop.end(); ++it)
            out << "  " << left << setw(16) << it->first << " qty " << setw(10) << qty(it->second.first)
                << " value " << money(it->second.second) << endl;
        out << "Invoices: " << sel.size() << "   Total billed: " << describe(totalBilled) << endl;
    }

    static void farmerSupply(ostream& out) {
        out << endl << "======================== FARMER-WISE SUPPLY ========================" << endl;
        if (lots.empty()) { out << "  No matching records found." << endl; return; }
        map<string, double> harvested, sold;
        map<string, int> lotCount;
        map<string, set<string> > crops;                    
        for (int i = 0; i < lots.size(); i++) {
            Lot& l = lots.data[i];
            harvested[l.farmerId] += l.harvested;
            sold[l.farmerId] += l.sold;
            lotCount[l.farmerId]++;
            Produce* p = produces.find(l.produceId);
            if (p != NULL) crops[l.farmerId].insert(p->getCrop());
        }
        for (map<string, double>::iterator it = harvested.begin(); it != harvested.end(); ++it) {
            string fid = it->first;
            Farmer* f = farmers.find(fid);
            out << fid << "  " << left << setw(18) << (f != NULL ? f->getName() : string("(unknown)"))
                << " lots " << lotCount[fid] << " | supplied " << qty(it->second)
                << " | sold " << qty(sold[fid]) << " | crops: ";
            bool first = true;
            for (set<string>::iterator c = crops[fid].begin(); c != crops[fid].end(); ++c) {
                if (!first) out << ", ";
                out << *c;
                first = false;
            }
            out << endl;
        }
    }

    static void buyerOrders(string buyerId, ostream& out) {
        out << endl << "========================= BUYER ORDERS " << (buyerId == "" ? "(all)" : "(" + buyerId + ")") << " =========================" << endl;
        int n = 0;
        int perStatus[5] = {0, 0, 0, 0, 0};
        for (int i = 0; i < orders.size(); i++) {
            Order& o = orders.data[i];
            if (buyerId != "" && o.getBuyerId() != buyerId) continue;
            out << o;
            perStatus[o.getStatus()]++;
            n++;
        }
        if (n == 0) { out << "  No matching records found." << endl; return; }
        out << "-----------------------------------------------------------------------------------------" << endl;
        out << "Orders: " << n;
        for (int s = 0; s < 5; s++)
            if (perStatus[s] > 0) out << "   " << STATUS_NAME[s] << ": " << perStatus[s];
        out << endl;
    }

    
    static double cumulativeRevenue(int n) {
        if (n == 0) return 0;
        return invoices.data[n - 1].total + cumulativeRevenue(n - 1);
    }
    static void revenue(ostream& out) {
        out << endl << "============================ REVENUE ============================" << endl;
        if (invoices.empty()) { out << "  No matching records found." << endl; return; }
        double billed = cumulativeRevenue(invoices.size());
        double collected = 0;
        for (int i = 0; i < invoices.size(); i++) collected += invoices.data[i].paid;
        vector<Invoice>::iterator big = max_element(invoices.data.begin(), invoices.data.end(), invoiceLess);
        out << "  Invoices          : " << invoices.size() << endl;
        out << "  Total billed      : " << money(billed) << endl;
        out << "  Payments received : " << money(collected) << endl;
        out << "  Outstanding       : " << money(round2(billed - collected)) << endl;
        out << "  Largest invoice   : " << big->id << " (" << money(big->total) << ")" << endl;
    }


    static void lotsWhere(bool (*test)(Lot&), string title, ostream& out) {
        out << endl << "=== " << title << " ===" << endl;
        vector<Lot> sel = filterVec<Lot>(lots.data, test);
        if (sel.empty()) { out << "  No matching records found." << endl; return; }
        for (int i = 0; i < (int)sel.size(); i++) out << sel[i] << endl;
    }
    static void pendingOrders(ostream& out) {
        out << endl << "=== PENDING ORDERS ===" << endl;
        vector<Order> sel = filterVec<Order>(orders.data, isPending);
        if (sel.empty()) { out << "  No matching records found." << endl; return; }
        for (int i = 0; i < (int)sel.size(); i++) out << sel[i];
    }
    static void overdue(string asOf, ostream& out) {
        out << endl << "=== OVERDUE INVOICES (unpaid > " << DUE_DAYS << " days, as of " << asOf << ") ===" << endl;
        int n = 0;
        for (int i = 0; i < invoices.size(); i++)
            if (invoices.data[i].isOverdue(asOf)) { invoices.data[i].display(out); n++; }
        if (n == 0) out << "  No matching records found." << endl;
    }


    static void sortedProduce(int field, ostream& out) {
        bool (*cmps[3])(Produce&, Produce&) = {byProduceName, byProducePrice, byProduceHarvest};
        out << endl << "=== PRODUCE SORTED ===" << endl;
        if (produces.empty()) { out << "  No matching records found." << endl; return; }
        vector<Produce> v = produces.data;
        sortVec<Produce>(v, cmps[field]);
        for (int i = 0; i < (int)v.size(); i++) v[i].display(out);
    }
    static void sortedLots(int field, ostream& out) {
        bool (*cmps[3])(Lot&, Lot&) = {byLotId, byLotAvailable, byLotHarvested};
        out << endl << "=== LOTS SORTED ===" << endl;
        if (lots.empty()) { out << "  No matching records found." << endl; return; }
        vector<Lot> v = lots.data;
        sortVec<Lot>(v, cmps[field]);
        for (int i = 0; i < (int)v.size(); i++) out << v[i] << endl;
    }
    static void produceByGrade(char grade, ostream& out) {
        out << endl << "=== PRODUCE OF GRADE " << grade << " ===" << endl;
        int n = 0;
        for (int i = 0; i < produces.size(); i++)
            if (produces.data[i].getGrade() == grade) { produces.data[i].display(out); n++; }
        if (n == 0) out << "  No matching records found." << endl;
    }
    static void ordersByStatus(int status, ostream& out) {
        out << endl << "=== ORDERS WITH STATUS " << STATUS_NAME[status] << " ===" << endl;
        int n = 0;
        for (int i = 0; i < orders.size(); i++)
            if ((int)orders.data[i].getStatus() == status) { out << orders.data[i]; n++; }
        if (n == 0) out << "  No matching records found." << endl;
    }
};

// ============================================================
// CLASS 9 : FileHandler (binary files for saving, text file for logs)
// ============================================================
class FileHandler {
    template <class T>
    static void saveTable(Table<T>& t, string file) {
        ofstream out(file.c_str(), ios::binary);
        if (!out) throw runtime_error("Cannot open '" + file + "' for writing.");
        writeVal<unsigned int>(out, MAGIC);
        writeVal<int>(out, t.size());
        for (int i = 0; i < t.size(); i++) t.data[i].save(out);
        out.flush();
        if (!out) throw runtime_error("Write error while saving '" + file + "'.");
    }
    template <class T>
    static void loadTable(Table<T>& t, string file) {
        ifstream in(file.c_str(), ios::binary);
        if (!in) throw runtime_error("File '" + file + "' is missing or cannot be opened.");
        if (readVal<unsigned int>(in) != MAGIC) throw runtime_error("File '" + file + "' is not a valid data file.");
        int n = readVal<int>(in);
        if (n < 0 || n > 1000000) throw runtime_error("File '" + file + "' has an impossible record count.");
        Table<T> temp;
        try {
            for (int i = 0; i < n; i++) {
                T rec;
                rec.load(in);
                temp.add(rec);
            }
        } catch (exception& e) {
            throw runtime_error("File '" + file + "' is damaged: " + e.what());
        }
        t = temp;
        for (int i = 0; i < t.size(); i++) T::syncSeq(t.data[i].getId());
    }
public:
    static void saveAll() {
        saveTable(farmers, "farmers.dat");
        saveTable(buyers, "buyers.dat");
        saveTable(produces, "produce.dat");
        saveTable(lots, "lots.dat");
        saveTable(orders, "orders.dat");
        saveTable(invoices, "invoices.dat");
    }
    
    static int loadAll() {
        int loaded = 0;
        for (int k = 0; k < 6; k++) {
            try {
                if (k == 0) loadTable(farmers, "farmers.dat");
                if (k == 1) loadTable(buyers, "buyers.dat");
                if (k == 2) loadTable(produces, "produce.dat");
                if (k == 3) loadTable(lots, "lots.dat");
                if (k == 4) loadTable(orders, "orders.dat");
                if (k == 5) loadTable(invoices, "invoices.dat");
                loaded++;
            } catch (exception& e) {
                cout << "  [Load warning] " << e.what() << endl;
            }
        }
        rebuildQueue();
        return loaded;
    }
    static void checkFile(string path) {
        ifstream in(path.c_str(), ios::binary);
        if (!in) throw runtime_error("File '" + path + "' does not exist or cannot be read.");
        in.seekg(0, ios::end);
        cout << "  File '" << path << "' opened OK (" << in.tellg() << " bytes)." << endl;
    }
    
    static bool selfTest() {
        Table<Lot> a;
        a.add(Lot("T1", "P001", "F001", "2025-01-15", 250.5));
        a.add(Lot("T2", "P002", "F002", "2025-02-01", MAX_LOT));      
        Table<Order> b;
        Order o("TO1", "B001", "2025-03-01");
        o += OrderItem("T1", "P001", 10.5, 40.0);
        o += OrderItem("T2", "P002", 3, 99.99);
        o += OrderItem("T3", "P003", 1, 5.0);                          
        b.add(o);
        a.get("T1").reserve(20);
        a.get("T1").commitSale(5);

        saveTable(a, "selftest_lots.dat");
        saveTable(b, "selftest_orders.dat");
        Table<Lot> a2;
        Table<Order> b2;
        loadTable(a2, "selftest_lots.dat");
        loadTable(b2, "selftest_orders.dat");
        remove("selftest_lots.dat");
        remove("selftest_orders.dat");

        bool ok = (a2.size() == 2 && b2.size() == 1);
        for (int i = 0; i < a.size() && ok; i++) {
            Lot* x = &a.data[i];
            Lot* y = a2.find(x->getId());
            ok = y != NULL && y->getProduceId() == x->getProduceId() && y->getFarmerId() == x->getFarmerId() &&
                 y->getDate() == x->getDate() && y->getHarvested() == x->getHarvested() &&
                 y->getAvailable() == x->getAvailable() && y->getReserved() == x->getReserved() &&
                 y->getSold() == x->getSold();
        }
        Order* o2 = b2.find("TO1");
        ok = ok && o2 != NULL && o2->itemCount() == 3 && o2->total() == o.total() && o2->getBuyerId() == "B001";
        return ok;
    }
};

void saveAllData() {
    try {
        FileHandler::saveAll();
        cout << "  All data saved. Goodbye!" << endl;
    } catch (exception& e) {
        cout << "  [Error] Could not save data: " << e.what() << endl;
    }
}

// ------------------------------------------------------------
// menus
// ------------------------------------------------------------
int showMenu(string title, vector<string> options) {
    cout << endl << "=== " << title << " ===" << endl;
    for (int i = 0; i < (int)options.size(); i++) cout << "  " << i + 1 << ". " << options[i] << endl;
    cout << "  0. Back / Exit" << endl;
    try {
        int c = getInt("Enter choice: ");
        if (c < 0 || c > (int)options.size()) {
            cout << "  [Error] Invalid menu option " << c << ". Please choose 0-" << options.size() << "." << endl;
            return -1;
        }
        return c;
    } catch (exception& e) {
        cout << "  [Error] Invalid menu option. " << e.what() << endl;
        return -1;
    }
}

string askKeep(string label, string current) {
    string s = getText("  " + label + " [" + current + "] (Enter = keep): ");
    return s == "" ? current : s;
}
string askDate(string label) {
    string d = getText(label + " (YYYY-MM-DD, Enter = today): ");
    return d == "" ? today() : d;
}
string askId(string label) { return upper(getText(label)); }


void addFarmer() {
    string id = askId("Farmer ID (Enter = auto-generate): ");
    if (id == "") id = newId(farmers);
    else if (farmers.find(id) != NULL) throw runtime_error("Farmer ID '" + id + "' already exists.");
    string name = getText("Name: ");
    string phone = getText("Phone (10 digits): ");
    string loc = getText("Village / location: ");
    string cert = getText("Organic certification ref: ");
    farmers.add(Farmer(id, name, phone, loc, cert));
    note("Farmer added " + id);
    cout << "  Farmer saved with ID " << id << "." << endl;
}
void modifyFarmer() {
    Farmer& f = farmers.get(askId("Farmer ID to modify: "));
    Farmer tmp = f;          
    tmp.setName(askKeep("Name", f.getName())).setPhone(askKeep("Phone", f.getPhone())).setLocation(askKeep("Location", f.getLocation()));
    tmp.setCert(askKeep("Certification", f.getCert()));
    f = tmp;
    note("Farmer modified " + f.getId());
    cout << "  Farmer updated." << endl;
}
void searchPeopleByName(bool wantFarmers) {
    string part = getText("Name contains: ");
    need("Search text", part);
    vector<Person*> all = allPeople();
    int n = 0;
    for (int i = 0; i < (int)all.size(); i++) {
        bool isFarmer = dynamic_cast<Farmer*>(all[i]) != NULL;
        if (isFarmer == wantFarmers && contains(all[i]->getName(), part)) { all[i]->display(); n++; }
    }
    if (n == 0) cout << "  No matching records found." << endl;
}
void listPeople(bool wantFarmers) {
    vector<Person*> list;
    vector<Person*> all = allPeople();
    for (int i = 0; i < (int)all.size(); i++)
        if ((dynamic_cast<Farmer*>(all[i]) != NULL) == wantFarmers) list.push_back(all[i]);
    if (list.empty()) { cout << "  No records available." << endl; return; }
    for (int i = 0; i < (int)list.size(); i++)           
        for (int j = i + 1; j < (int)list.size(); j++)
            if (*list[j] < *list[i]) swap(list[i], list[j]);
    for (int i = 0; i < (int)list.size(); i++) list[i]->display();
    cout << "  (" << list.size() << " record(s), sorted by name)" << endl;
}
void farmerMenu() {
    while (true) {
        vector<string> opt = {"Add farmer", "Modify farmer", "Search by ID", "Search by name", "Display all (sorted by name)"};
        int c = showMenu("FARMERS", opt);
        if (c == 0) return;
        try {
            if (c == 1) addFarmer();
            else if (c == 2) modifyFarmer();
            else if (c == 3) {
                Farmer* f = farmers.find(askId("Farmer ID: "));
                if (f == NULL) cout << "  Farmer not found." << endl;
                else f->display();
            }
            else if (c == 4) searchPeopleByName(true);
            else if (c == 5) listPeople(true);
        } catch (exception& e) {
            cout << "  [Error] " << e.what() << endl;
        }
    }
}


void addBuyer() {
    string id = askId("Buyer ID (Enter = auto-generate): ");
    if (id == "") id = newId(buyers);
    else if (buyers.find(id) != NULL) throw runtime_error("Buyer ID '" + id + "' already exists.");
    string name = getText("Name: ");
    string phone = getText("Phone (10 digits): ");
    string addr = getText("Address: ");
    string type = getText("Type (Retail / Wholesale / Restaurant): ");
    buyers.add(Buyer(id, name, phone, addr, type));
    note("Buyer added " + id);
    cout << "  Buyer saved with ID " << id << "." << endl;
}
void modifyBuyer() {
    Buyer& b = buyers.get(askId("Buyer ID to modify: "));
    Buyer tmp = b;
    tmp.setName(askKeep("Name", b.getName())).setPhone(askKeep("Phone", b.getPhone())).setLocation(askKeep("Address", b.getLocation()));
    tmp.setType(askKeep("Type", b.getType()));
    b = tmp;
    note("Buyer modified " + b.getId());
    cout << "  Buyer updated." << endl;
}
void buyerMenu() {
    while (true) {
        vector<string> opt = {"Add buyer", "Modify buyer", "Search by ID", "Search by name", "Display all (sorted by name)"};
        int c = showMenu("BUYERS", opt);
        if (c == 0) return;
        try {
            if (c == 1) addBuyer();
            else if (c == 2) modifyBuyer();
            else if (c == 3) {
                Buyer* b = buyers.find(askId("Buyer ID: "));
                if (b == NULL) cout << "  Buyer not found." << endl;
                else b->display();
            }
            else if (c == 4) searchPeopleByName(false);
            else if (c == 5) listPeople(false);
        } catch (exception& e) {
            cout << "  [Error] " << e.what() << endl;
        }
    }
}


void addProduce() {
    string id = askId("Produce ID (Enter = auto-generate): ");
    if (id == "") id = newId(produces);
    else if (produces.find(id) != NULL) throw runtime_error("Produce ID '" + id + "' already exists.");
    string crop = getText("Crop name: ");
    string cert = getText("Organic certification ref: ");
    string g = getText("Grade (A/B/C): ");
    string unit = getText("Unit (kg/dozen/bunch/litre): ");
    string date = getText("Harvest date (YYYY-MM-DD): ");
    double price = getDouble("Price per unit: ");
    need("Grade", g);
    produces.add(Produce(id, crop, cert, g[0], unit, date, price));
    note("Produce added " + id);
    cout << "  Produce saved with ID " << id << "." << endl;
}
void modifyProduce() {
    Produce& p = produces.get(askId("Produce ID to modify: "));
    Produce tmp = p;
    tmp.setCrop(askKeep("Crop", p.getCrop())).setCert(askKeep("Certification", p.getCert()));
    string g = askKeep("Grade", string(1, p.getGrade()));
    tmp.setGrade(g[0]);
    tmp.setUnit(askKeep("Unit", p.getUnit())).setHarvest(askKeep("Harvest date", p.getHarvest()));
    string pr = askKeep("Price", qty(p.getPrice()));
    try {
        tmp.setPrice(stod(pr));
    } catch (invalid_argument& e) {
        throw runtime_error("'" + pr + "' is not a valid price.");
    }
    p = tmp;
    note("Produce modified " + p.getId());
    cout << "  Produce updated." << endl;
}
void searchProduce() {
    vector<string> opt = {"By ID", "By crop name", "By grade"};
    int how = showMenu("SEARCH PRODUCE", opt);
    if (how == 1) {
        Produce* p = produces.find(askId("Produce ID: "));
        if (p == NULL) cout << "  Produce not found." << endl;
        else p->display();
    } else if (how == 2) {
        string part = getText("Crop name contains: ");
        need("Search text", part);
        int n = 0;
        for (int i = 0; i < produces.size(); i++)
            if (contains(produces.data[i].getCrop(), part)) { produces.data[i].display(); n++; }
        if (n == 0) cout << "  No matching records found." << endl;
    } else if (how == 3) {
        string g = upper(getText("Grade (A/B/C): "));
        need("Grade", g);
        Report::produceByGrade(g[0], cout);
    }
}
void produceMenu() {
    while (true) {
        vector<string> opt = {"Add produce", "Modify produce", "Update price only", "Search / filter", "Display all",
                              "Sort by name", "Sort by price", "Sort by harvest date"};
        int c = showMenu("PRODUCE CATALOGUE", opt);
        if (c == 0) return;
        try {
            if (c == 1) addProduce();
            else if (c == 2) modifyProduce();
            else if (c == 3) {
                Produce& p = produces.get(askId("Produce ID: "));
                p.setPrice(getDouble("New price: "));
                note("Price updated " + p.getId());
                cout << "  Price updated to " << money(p.getPrice()) << "." << endl;
            }
            else if (c == 4) searchProduce();
            else if (c == 5) {
                if (produces.empty()) cout << "  No produce in the catalogue." << endl;
                for (int i = 0; i < produces.size(); i++) produces.data[i].display();
            }
            else if (c == 6) Report::sortedProduce(0, cout);
            else if (c == 7) Report::sortedProduce(1, cout);
            else if (c == 8) Report::sortedProduce(2, cout);
        } catch (exception& e) {
            cout << "  [Error] " << e.what() << endl;
        }
    }
}


void addLotMenu() {
    string id = askId("Lot ID (Enter = auto-generate): ");
    if (id == "") id = newId(lots);
    else if (lots.find(id) != NULL) throw runtime_error("Lot ID '" + id + "' already exists.");
    string prod = askId("Produce ID: ");
    string farmer = askId("Farmer ID: ");
    string date = askDate("Lot (harvest) date");
    double q = getDouble("Harvested quantity: ");
    addLot(Lot(id, prod, farmer, date, q));
    note("Lot added " + id);
    cout << "  Lot saved with ID " << id << "." << endl;
}
void inventoryMenu() {
    while (true) {
        vector<string> opt = {"Add lot", "Add more harvest to a lot", "Write off spoiled stock", "Search lot by ID",
                              "Display all lots", "Sort by lot ID", "Sort by available qty", "Sort by harvested qty",
                              "Verify inventory consistency"};
        int c = showMenu("LOT-WISE INVENTORY", opt);
        if (c == 0) return;
        try {
            if (c == 1) addLotMenu();
            else if (c == 2) {
                Lot& l = lots.get(askId("Lot ID: "));
                double q = getDouble("Additional harvested quantity: ");
                if (storedFrom(0) + q > WAREHOUSE + 0.000001)
                    throw runtime_error("Warehouse capacity " + qty(WAREHOUSE) + " would be exceeded.");
                l += q;
                note("Harvest added to lot " + l.getId());
                cout << "  " << l << endl;
            }
            else if (c == 3) {
                Lot& l = lots.get(askId("Lot ID: "));
                l.writeOff(getDouble("Quantity spoiled: "));
                note("Write-off on lot " + l.getId());
                cout << "  " << l << endl;
            }
            else if (c == 4) {
                Lot* l = lots.find(askId("Lot ID: "));
                if (l == NULL) cout << "  Lot not found." << endl;
                else cout << "  " << *l << endl;
            }
            else if (c == 5) {
                if (lots.empty()) cout << "  No lots recorded." << endl;
                for (int i = 0; i < lots.size(); i++) cout << "  " << lots.data[i] << endl;
            }
            else if (c == 6) Report::sortedLots(0, cout);
            else if (c == 7) Report::sortedLots(1, cout);
            else if (c == 8) Report::sortedLots(2, cout);
            else if (c == 9) {
                int bad = filterVec<Lot>(lots.data, lotBad).size();
                if (bad == 0) cout << "  All lots are consistent (harvested = available + reserved + sold)." << endl;
                else cout << "  WARNING: " << bad << " lot(s) are inconsistent!" << endl;
            }
        } catch (exception& e) {
            cout << "  [Error] " << e.what() << endl;
        }
    }
}


void placeOrderMenu() {
    string buyer = askId("Buyer ID: ");
    if (buyers.find(buyer) == NULL) throw runtime_error("Buyer '" + buyer + "' is not registered.");
    string date = askDate("Order date");
    vector<string> lotIds;
    vector<double> quantities;
    while (true) {
        string lot = askId("  Lot ID: ");
        double q = getDouble("  Quantity: ");
        lotIds.push_back(lot);
        quantities.push_back(q);
        if (lower(getText("  Add another item? (y/N): ")) != "y") break;
    }
    string id = placeOrder(buyer, date, lotIds, quantities);
    cout << "  Order " << id << " placed (PENDING). Stock reserved." << endl;
    cout << orders.get(id);
}
void orderMenu() {
    while (true) {
        vector<string> opt = {"Place order", "Search order by ID", "Display all orders", "Filter orders by status",
                              "Confirm one order (creates invoice)", "Process ALL pending orders (FIFO queue)",
                              "Cancel pending order", "Dispatch order", "Mark order delivered"};
        int c = showMenu("ORDERS", opt);
        if (c == 0) return;
        try {
            if (c == 1) placeOrderMenu();
            else if (c == 2) {
                Order* o = orders.find(askId("Order ID: "));
                if (o == NULL) cout << "  Order not found." << endl;
                else cout << "  " << *o;
            }
            else if (c == 3) Report::buyerOrders("", cout);
            else if (c == 4) {
                cout << "  0=PENDING 1=CONFIRMED 2=DISPATCHED 3=DELIVERED 4=CANCELLED" << endl;
                int s = getInt("  Status number: ");
                if (s < 0 || s > 4) throw runtime_error("Status number must be 0-4.");
                Report::ordersByStatus(s, cout);
            }
            else if (c == 5) {
                string id = askId("Order ID: ");
                string inv = confirmOrder(id, askDate("Invoice date"));
                cout << "  Order confirmed. Invoice " << inv << " generated." << endl;
            }
            else if (c == 6) {
                int n = processQueue(askDate("Invoice date"));
                if (n > 0) cout << "  " << n << " order(s) processed in arrival order." << endl;
                else cout << "  No pending orders in the queue." << endl;
            }
            else if (c == 7) {
                string id = askId("Order ID: ");
                cancelOrder(id);
                cout << "  Order " << id << " cancelled; reserved stock returned to the lots." << endl;
            }
            else if (c == 8) {
                string id = askId("Order ID: ");
                string veh = getText("Vehicle number: ");
                string addr = getText("Delivery address: ");
                dispatchOrder(id, veh, addr, askDate("Dispatch date"));
                cout << "  Order " << id << " dispatched. Stock moved from reserved to sold." << endl;
            }
            else if (c == 9) {
                string id = askId("Order ID: ");
                deliverOrder(id, askDate("Delivery date"));
                cout << "  Order " << id << " marked DELIVERED." << endl;
            }
        } catch (exception& e) {
            cout << "  [Error] " << e.what() << endl;
        }
    }
}


void invoiceMenu() {
    while (true) {
        vector<string> opt = {"View invoice (full)", "Display all invoices", "Record payment",
                              "Export invoice to text file", "Show unpaid / partially paid invoices"};
        int c = showMenu("INVOICES & PAYMENTS", opt);
        if (c == 0) return;
        try {
            if (c == 1 || c == 4) {
                Invoice& inv = invoices.get(askId("Invoice ID: "));
                Order& o = orders.get(inv.getOrderId());
                Buyer* b = buyers.find(inv.getBuyerId());
                string bn = (b != NULL) ? b->getName() : "?";
                if (c == 1) inv.displayFull(o, bn);
                else {
                    string fn = "invoice_" + inv.getId() + ".txt";
                    inv.exportText(fn, o, bn);
                    cout << "  Invoice written to " << fn << endl;
                }
            }
            else if (c == 2) {
                if (invoices.empty()) cout << "  No invoices generated yet." << endl;
                for (int i = 0; i < invoices.size(); i++) invoices.data[i].display();
            }
            else if (c == 3) {
                string id = askId("Invoice ID: ");
                cout << "  Outstanding: " << money(invoices.get(id).balance()) << endl;
                string date = askDate("Payment date");
                double amt = getDouble("Amount paid: ");
                string mode = getText("Mode (Cash/UPI/Bank): ");
                makePayment(id, date, amt, mode);
                Invoice& after = invoices.get(id);
                cout << "  Payment recorded. Outstanding now " << money(after.balance()) << " [" << after.payStatus() << "]" << endl;
            }
            else if (c == 5) {
                int n = 0;
                for (int i = 0; i < invoices.size(); i++)
                    if (invoices.data[i].balance() > 0) { invoices.data[i].display(); n++; }
                if (n == 0) cout << "  No matching records found." << endl;
            }
        } catch (exception& e) {
            cout << "  [Error] " << e.what() << endl;
        }
    }
}


void runReport(int which, string a, string b, ostream& out) {
    if (which == 1) Report::stock(out);
    else if (which == 2) Report::sales(a, b, out);
    else if (which == 3) Report::farmerSupply(out);
    else if (which == 4) Report::buyerOrders(a, out);
    else if (which == 5) Report::revenue(out);
    else if (which == 6) Report::lotsWhere(Report::isLowStock, "LOW-STOCK LOTS (< " + qty(LOW_STOCK) + ")", out);
    else if (which == 7) Report::lotsWhere(Report::isOutOfStock, "OUT-OF-STOCK LOTS", out);
    else if (which == 8) Report::pendingOrders(out);
    else if (which == 9) Report::overdue(today(), out);
}
void showReport(int which, string a = "", string b = "") {
    runReport(which, a, b, cout);
    string ans = getText("\nExport this report to a text file? (y/N): ");
    if (lower(ans) == "y") {
        string fn = "report_" + today() + ".txt";
        ofstream f(fn.c_str());
        if (!f) throw runtime_error("Cannot create '" + fn + "'.");
        runReport(which, a, b, f);
        cout << "  Report saved to " << fn << endl;
    }
}
void reportMenu() {
    while (true) {
        vector<string> opt = {"Stock report", "Sales report (date range)", "Farmer-wise supply", "Buyer orders",
                              "Revenue summary", "Low-stock lots", "Out-of-stock lots", "Pending orders", "Overdue invoices"};
        int c = showMenu("REPORTS", opt);
        if (c == 0) return;
        try {
            if (c == 2) {
                string from = getText("From date (YYYY-MM-DD): ");
                string to = getText("To date   (YYYY-MM-DD): ");
                checkDate("From date", from);
                checkDate("To date", to);
                if (from > to) throw runtime_error("'From' date must not be after 'To' date.");
                showReport(2, from, to);
            }
            else if (c == 4) {
                string b = askId("Buyer ID (Enter = all buyers): ");
                if (b != "" && buyers.find(b) == NULL) throw runtime_error("Buyer '" + b + "' is not registered.");
                showReport(4, b);
            }
            else showReport(c);
        } catch (exception& e) {
            cout << "  [Error] " << e.what() << endl;
        }
    }
}


void fileMenu() {
    while (true) {
        vector<string> opt = {"Save all data now", "Reload data from files", "Binary save/load self-test", "Check whether a file exists"};
        int c = showMenu("FILE OPERATIONS", opt);
        if (c == 0) return;
        try {
            if (c == 1) {
                FileHandler::saveAll();
                cout << "  All records saved." << endl;
            }
            else if (c == 2) {
                int n = FileHandler::loadAll();
                cout << "  Loaded " << n << " of 6 data files." << endl;
            }
            else if (c == 3) {
                if (FileHandler::selfTest()) cout << "  Self-test PASSED: restored fields match saved fields." << endl;
                else cout << "  Self-test FAILED: data mismatch!" << endl;
            }
            else if (c == 4) FileHandler::checkFile(getText("File path: "));
        } catch (exception& e) {
            cout << "  [Error] " << e.what() << endl;
        }
    }
}

void showDirectory() {
    vector<Person*> all = allPeople();
    if (all.empty()) { cout << "  No farmers or buyers registered." << endl; return; }
    for (int i = 0; i < (int)all.size(); i++)
        for (int j = i + 1; j < (int)all.size(); j++)
            if (*all[j] < *all[i]) swap(all[i], all[j]);
    for (int i = 0; i < (int)all.size(); i++) all[i]->display();      
    cout << "  Registered parties: " << Person::getTotal() << endl;
}
void showActivity() {
    stack<string> copy = history;
    if (copy.empty()) { cout << "  No activity in this session." << endl; return; }
    for (int i = 0; i < 10 && !copy.empty(); i++) {
        cout << "  - " << copy.top() << endl;
        copy.pop();
    }
}

int main() {
    cout << "==============================================================" << endl;
    cout << "  ORGANIC FARM PRODUCE TRADING & INVENTORY MANAGEMENT SYSTEM" << endl;
    cout << "==============================================================" << endl;

    int n = FileHandler::loadAll();
    if (n == 6) cout << "  Previous data restored." << endl;
    else cout << "  Started with " << n << " of 6 data files loaded (missing files start empty)." << endl;

    while (true) {
        vector<string> opt = {"Farmers", "Buyers", "Produce catalogue", "Lot-wise inventory", "Orders",
                              "Invoices & payments", "Reports", "File operations",
                              "Directory of all farmers & buyers", "Recent activity"};
        int c = showMenu("MAIN MENU", opt);
        if (c == 0) break;
        if (c == 1) farmerMenu();
        else if (c == 2) buyerMenu();
        else if (c == 3) produceMenu();
        else if (c == 4) inventoryMenu();
        else if (c == 5) orderMenu();
        else if (c == 6) invoiceMenu();
        else if (c == 7) reportMenu();
        else if (c == 8) fileMenu();
        else if (c == 9) showDirectory();
        else if (c == 10) showActivity();
    }
    saveAllData();
    return 0;
<<<<<<< HEAD
}
=======
}
>>>>>>> 72f84b0bcda03b7a64a3d37f16d5e3a26e7d45b3
