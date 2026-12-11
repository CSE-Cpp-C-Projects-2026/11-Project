#ifndef BUYER_CPP
#define BUYER_CPP

#include "person.cpp"

class Buyer : public Person {
    string type;                    
    static int nextSeq;

    static string normalizeType(const string& t) {
        static const char* kinds[3] = {"Retail", "Wholesale", "Restaurant"};
        for (int i = 0; i < 3; ++i)
            if (toLower(trim(t)) == toLower(kinds[i])) return kinds[i];
        throw ValidationError("Buyer type must be Retail, Wholesale or Restaurant.");
    }
public:
    Buyer() : Person(), type("Retail") {}
    Buyer(const string& id, const string& name, const string& phone,
          const string& address, const string& type_)
        : Person(id, name, phone, address), type(normalizeType(type_)) {}
    Buyer(const Buyer&) = default;
    Buyer& operator=(const Buyer&) = default;

    const string& getType() const { return type; }
    Buyer& setType(const string& t) { type = normalizeType(t); return *this; }

    string role() const override { return "Buyer"; }
    double discountRate() const override {          
        if (type == "Wholesale") return 5.0;
        if (type == "Restaurant") return 3.0;
        return 0.0;
    }
    void display(ostream& out = cout) const override {
        Person::display(out);
        out << " | Type: " << type << " (discount " << discountRate() << "%)\n";
    }
    void serialize(ostream& o) const override { Person::serialize(o); writeStr(o, type); }
    void deserialize(istream& i) override { Person::deserialize(i); type = readStr(i); }

    static string generateId() { return makeId('B', nextSeq++); }
    static void syncSeq(const string& id) {
        int n = numericSuffix(id, 'B');
        if (n >= nextSeq) nextSeq = n + 1;
    }
};
int Buyer::nextSeq = 1;

#endif
