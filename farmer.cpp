#ifndef FARMER_CPP
#define FARMER_CPP

#include "Person.cpp"

class Farmer : public Person {
    string certRef;                
    static int nextSeq;
public:
    Farmer() : Person(), certRef() {}
    Farmer(const string& id, const string& name, const string& phone,
           const string& location, const string& cert)
        : Person(id, name, phone, location), certRef(trim(cert)) {
        requireText("Organic certification reference", certRef);
    }
    Farmer(const Farmer&) = default;
    Farmer& operator=(const Farmer&) = default;

    const string& getCertRef() const { return certRef; }
    Farmer& setCertRef(const string& c) { requireText("Organic certification reference", c); certRef = trim(c); return *this; }

    string role() const override { return "Farmer"; }
    double discountRate() const override { return 0.0; }

    void display(ostream& out = cout) const override {
        Person::display(out);
        out << " | Cert: " << certRef << "\n";
    }
    void serialize(ostream& o) const override { Person::serialize(o); writeStr(o, certRef); }
    void deserialize(istream& i) override { Person::deserialize(i); certRef = readStr(i); }

    static string generateId() { return makeId('F', nextSeq++); }
    static void syncSeq(const string& id) {
        int n = numericSuffix(id, 'F');
        if (n >= nextSeq) nextSeq = n + 1;
    }
};
int Farmer::nextSeq = 1;

#endif