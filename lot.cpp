#ifndef LOT_CPP
#define LOT_CPP

#include "Utils.cpp"

class Lot {
    string id, produceId, farmerId, lotDate;
    double harvested, available, reserved, sold;
    static int nextSeq;

    friend class Report;                                   
    friend ostream& operator<<(ostream& out, const Lot& l); 
public:
    Lot() : id(), produceId(), farmerId(), lotDate(), harvested(0), available(0), reserved(0), sold(0) {}
    Lot(const string& id_, const string& prod, const string& farmer, const string& date, double harvestedQty)
        : id(id_), produceId(prod), farmerId(farmer), lotDate(date),
          harvested(harvestedQty), available(harvestedQty), reserved(0), sold(0) {
        requireId(id);
        requireText("Produce ID", produceId);
        requireText("Farmer ID", farmerId);
        requireDate("Lot date", lotDate);
        requireRange("Harvested quantity", harvestedQty, 0.01, MAX_LOT_QTY);
    }
    Lot(const Lot&) = default;
    Lot& operator=(const Lot&) = default;

    const string& getId() const { return id; }
    const string& getProduceId() const { return produceId; }
    const string& getFarmerId() const { return farmerId; }
    const string& getDate() const { return lotDate; }
    double getHarvested() const { return harvested; }
    double getAvailable() const { return available; }
    double getReserved() const { return reserved; }
    double getSold() const { return sold; }

    
    void addHarvest(double q) {
        requireRange("Quantity", q, 0.01, MAX_LOT_QTY);
        if (harvested + q > MAX_LOT_QTY + 1e-9)
            throw StockError("Lot capacity exceeded: a lot can hold at most " + qty(MAX_LOT_QTY) +
                             " (currently " + qty(harvested) + ").");
        harvested += q; available += q;
    }
    Lot& operator+=(double q) { addHarvest(q); return *this; }    
    void reserve(double q) {                                      
        requireRange("Quantity", q, 0.01, MAX_ORDER_QTY);
        if (q > available + 1e-9)
            throw StockError("Lot " + id + " has only " + qty(available) + " available; requested " + qty(q) + ".");
        available -= q; reserved += q;
    }
    void release(double q) {                                      
        if (q > reserved + 1e-9) throw StockError("Cannot release more than reserved in lot " + id + ".");
        reserved -= q; available += q;
    }
    void commitSale(double q) {                                    
        if (q > reserved + 1e-9) throw StockError("Cannot sell more than reserved in lot " + id + ".");
        reserved -= q; sold += q;
    }
    void writeOff(double q) {                                      
        requireRange("Write-off quantity", q, 0.01, MAX_LOT_QTY);
        if (q > available + 1e-9) throw StockError("Only " + qty(available) + " available to write off in lot " + id + ".");
        available -= q; harvested -= q;
    }
    bool isConsistent() const {
        return fabs(harvested - (available + reserved + sold)) < 0.001 &&
               available > -0.001 && reserved > -0.001 && sold > -0.001;
    }

    bool operator<(const Lot& o) const { return available < o.available; }   

    void serialize(ostream& o) const {
        writeStr(o, id); writeStr(o, produceId); writeStr(o, farmerId); writeStr(o, lotDate);
        writePod<double>(o, harvested); writePod<double>(o, available);
        writePod<double>(o, reserved);  writePod<double>(o, sold);
    }
    void deserialize(istream& i) {
        id = readStr(i); produceId = readStr(i); farmerId = readStr(i); lotDate = readStr(i);
        harvested = readPod<double>(i); available = readPod<double>(i);
        reserved = readPod<double>(i);  sold = readPod<double>(i);
    }

    static string generateId() { return makeId('L', nextSeq++); }
    static void syncSeq(const string& id) {
        int n = numericSuffix(id, 'L');
        if (n >= nextSeq) nextSeq = n + 1;
    }
};
int Lot::nextSeq = 1;

ostream& operator<<(ostream& out, const Lot& l) {
    out << left << setw(7) << l.id << "| Prod " << setw(6) << l.produceId << "| Farmer " << setw(6) << l.farmerId
        << "| " << l.lotDate << " | Harv " << right << setw(9) << qty(l.harvested)
        << " | Avail " << setw(9) << qty(l.available) << " | Resv " << setw(9) << qty(l.reserved)
        << " | Sold " << setw(9) << qty(l.sold) << left;
    return out;
}

#endif