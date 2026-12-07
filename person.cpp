#ifndef PERSON_CPP
#define PERSON_CPP

#include "Utils.cpp"

class Person {
protected:
    string id, name, phone, location;
    static int totalPersons;                       

    void validate() const {
        requireId(id);
        requireText("Name", name);
        if (!isValidPhone(phone)) throw ValidationError("Phone must be exactly 10 digits.");
        requireText("Location", location);
    }

public:
    Person() : id(), name(), phone(), location() { ++totalPersons; }                
    Person(const string& id_, const string& name_, const string& phone_, const string& loc_)
        : id(id_), name(trim(name_)), phone(phone_), location(trim(loc_)) {          
        validate();
        ++totalPersons;
    }
    Person(const Person& o) : id(o.id), name(o.name), phone(o.phone), location(o.location) { 
        ++totalPersons;
    }
    Person& operator=(const Person&) = default;
    virtual ~Person() { --totalPersons; }

    const string& getId() const { return id; }
    const string& getName() const { return name; }
    const string& getPhone() const { return phone; }
    const string& getLocation() const { return location; }

    
    Person& setName(const string& n) { requireText("Name", n); name = trim(n); return *this; }
    Person& setPhone(const string& p) {
        if (!isValidPhone(p)) throw ValidationError("Phone must be exactly 10 digits.");
        phone = p; return *this;
    }
    Person& setLocation(const string& l) { requireText("Location", l); location = trim(l); return *this; }

    virtual string role() const = 0;               
    virtual double discountRate() const = 0;       
    virtual void display(ostream& out = cout) const {   
        out << left << setw(7) << role() << "| " << setw(7) << id << "| " << setw(20) << name
            << "| " << phone << " | " << location;
    }
    virtual void serialize(ostream& o) const {
        writeStr(o, id); writeStr(o, name); writeStr(o, phone); writeStr(o, location);
    }
    virtual void deserialize(istream& i) {
        id = readStr(i); name = readStr(i); phone = readStr(i); location = readStr(i);
    }

    bool operator<(const Person& o) const { return toLower(name) < toLower(o.name); }  
    static int getTotalPersons() { return totalPersons; }
};
int Person::totalPersons = 0;

#endif