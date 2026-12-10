#ifndef PRODUCE_CPP
#define PRODUCE_CPP

#include "Utils.cpp"

class Produce {
    string id, cropName, certRef;
    char grade;                     
    string unit;                    
    string harvestDate;
    double price;                   
    static int nextSeq;

    static string normalizeUnit(const string& u) {
        static const char* units[4] = {"kg", "dozen", "bunch", "litre"};
        for (int i = 0; i < 4; ++i)
            if (toLower(trim(u)) == units[i]) return units[i];
        throw ValidationError("Unit must be one of: kg, dozen, bunch, litre.");
    }
    static char checkGrade(char g) {
        g = (char)toupper((unsigned char)g);
        if (g != 'A' && g != 'B' && g != 'C') throw ValidationError("Grade must be A, B or C.");
        return g;
    }
    static void checkHarvest(const string& d) {
        requireDate("Harvest date", d);
        if (d > today()) throw ValidationError("Harvest date cannot be in the future.");
    }
public:
    Produce() : id(), cropName(), certRef(), grade('A'), unit("kg"), harvestDate(), price(0) {}
    Produce(const string& id_, const string& crop, const string& cert, char grade_,
            const string& unit_, const string& harvest, double price_)
        : id(id_), cropName(trim(crop)), certRef(trim(cert)), grade(' '), unit(), harvestDate(harvest), price(price_) {
        requireId(id);
        requireText("Crop name", cropName);
        requireText("Certification reference", certRef);
        grade = checkGrade(grade_);
        unit = normalizeUnit(unit_);
        checkHarvest(harvestDate);
        requireRange("Price", price, 0.01, MAX_PRICE);
    }
    Produce(const Produce&) = default;
    Produce& operator=(const Produce&) = default;

    const string& getId() const { return id; }
    const string& getCrop() const { return cropName; }
    const string& getCertRef() const { return certRef; }
    char getGrade() const { return grade; }
    const string& getUnit() const { return unit; }
    const string& getHarvestDate() const { return harvestDate; }
    double getPrice() const { return price; }

    Produce& setCrop(const string& c) { requireText("Crop name", c); cropName = trim(c); return *this; }
    Produce& setCertRef(const string& c) { requireText("Certification reference", c); certRef = trim(c); return *this; }
    Produce& setGrade(char g) { grade = checkGrade(g); return *this; }
    Produce& setUnit(const string& u) { unit = normalizeUnit(u); return *this; }-+
    Produce& setHarvestDate(const string& d) { checkHarvest(d); harvestDate = d; return *this; }
    Produce& setPrice(double p) { requireRange("Price", p, 0.01, MAX_PRICE); price = p; return *this; }

    bool operator==(const Produce& o) const { return id == o.id; }     

    void display(ostream& out = cout) const {
        out << left << setw(7) << id << "| " << setw(16) << cropName << "| Grade " << grade
            << " | " << setw(6) << unit << "| Harvest " << harvestDate << " | " << setw(10) << money(price)
            << "| Cert: " << certRef << "\n";
    }
    void serialize(ostream& o) const {
        writeStr(o, id); writeStr(o, cropName); writeStr(o, certRef);
        writePod<char>(o, grade); writeStr(o, unit); writeStr(o, harvestDate); writePod<double>(o, price);
    }
    void deserialize(istream& i) {
        id = readStr(i); cropName = readStr(i); certRef = readStr(i);
        grade = readPod<char>(i); unit = readStr(i); harvestDate = readStr(i); price = readPod<double>(i);
    }

    static string generateId() { return makeId('P', nextSeq++); }
    static void syncSeq(const string& id) {
        int n = numericSuffix(id, 'P');
        if (n >= nextSeq) nextSeq = n + 1;
    }
};
int Produce::nextSeq = 1;

#endif