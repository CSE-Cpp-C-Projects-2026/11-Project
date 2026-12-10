#ifndef REPORT_CPP
#define REPORT_CPP

#include "Database.cpp"

class Report {
    static const char* line() { return "-----------------------------------------------------------------------------------------\n"; }
    static void empty(ostream& out) { out << "  No matching records found.\n"; }

    struct FarmerSupply {
        int lots = 0;
        double harvested = 0, sold = 0;
        set<string> crops;                        
    };
public:
    
    static bool byProduceName(const Produce& a, const Produce& b) { return toLower(a.getCrop()) < toLower(b.getCrop()); }
    static bool byProducePrice(const Produce& a, const Produce& b) { return a.getPrice() < b.getPrice(); }
    static bool byProduceHarvest(const Produce& a, const Produce& b) { return a.getHarvestDate() < b.getHarvestDate(); }
    static bool byLotId(const Lot& a, const Lot& b) { return a.getId() < b.getId(); }
    static bool byLotAvailable(const Lot& a, const Lot& b) { return b < a; }          
    static bool byLotHarvested(const Lot& a, const Lot& b) { return a.getHarvested() > b.getHarvested(); }
    static bool isLowStock(const Lot& l) { return l.getAvailable() > 0 && l.getAvailable() < LOW_STOCK_LIMIT; }
    static bool isOutOfStock(const Lot& l) { return l.getAvailable() <= 0; }
    static bool isPending(const Order& o) { return o.getStatus() == OrderStatus::PENDING; }

    
    static void stock(const Database& db, ostream& out) {
        out << "\n=========================== STOCK REPORT ===========================\n";
        if (db.lots.empty()) { empty(out); return; }
        double grid[3][4] = {};                     
        double largest = 0;
        for (const Lot& l : db.lots.all()) {
            out << l << "\n";
            largest = maxOf(largest, l.harvested);  
            const Produce* p = db.produce.findById(l.produceId);
            if (!p) continue;
            int g = p->getGrade() - 'A';
            grid[g][0] += l.harvested; grid[g][1] += l.available; grid[g][2] += l.reserved; grid[g][3] += l.sold;
        }
        out << line() << "Grade-wise totals:\n" << "  Grade |  Harvested |  Available |   Reserved |       Sold\n";
        for (int g = 0; g < 3; ++g) {
            out << "    " << char('A' + g) << "   ";
            for (int c = 0; c < 4; ++c) out << "| " << right << setw(10) << qty(grid[g][c]) << " ";
            out << left << "\n";
        }
        out << "Largest lot harvest: " << qty(largest) << "   Warehouse in use: " << qty(db.storedFrom(0))
            << " / " << qty(WAREHOUSE_CAPACITY) << "\n";
    }


    static void sales(const Database& db, const string& from, const string& to, ostream& out) {
        out << "\n================ SALES REPORT " << from << " to " << to << " ================\n";
        vector<const Invoice*> sel;
        for (const Invoice& inv : db.invoices.all())
            if (inv.invoiceDate >= from && inv.invoiceDate <= to) sel.push_back(&inv);
        if (sel.empty()) { empty(out); return; }
        sort(sel.begin(), sel.end(), [](const Invoice* a, const Invoice* b) { return a->invoiceDate < b->invoiceDate; });
        map<string, pair<double, double>> perCrop;  // crop -> (qty, amount)
        for (const Invoice* inv : sel) {
            inv->display(out);
            const Order* o = db.orders.findById(inv->orderId);
            if (!o) continue;
            for (int i = 0; i < o->itemCount(); ++i) {
                const OrderItem& it = o->item(i);
                const Produce* p = db.produce.findById(it.produceId);
                string crop = p ? p->getCrop() : it.produceId;
                perCrop[crop].first += it.qty;
                perCrop[crop].second += it.amount();
            }
        }
        double total = accumulate(sel.begin(), sel.end(), 0.0, [](double s, const Invoice* i) { return s + i->total; });
        out << line() << "Crop-wise sales (before discount/tax):\n";
        for (auto it = perCrop.begin(); it != perCrop.end(); ++it)
            out << "  " << left << setw(16) << it->first << " qty " << setw(10) << qty(it->second.first)
                << " value " << money(it->second.second) << "\n";
        out << "Invoices: " << sel.size() << "   Total billed: " << describe(total) << "\n";
    }

    
    static void farmerSupply(const Database& db, ostream& out) {
        out << "\n======================== FARMER-WISE SUPPLY ========================\n";
        if (db.lots.empty()) { empty(out); return; }
        map<string, FarmerSupply> m;
        for (const Lot& l : db.lots.all()) {
            FarmerSupply& s = m[l.farmerId];
            ++s.lots; s.harvested += l.harvested; s.sold += l.sold;
            if (const Produce* p = db.produce.findById(l.produceId)) s.crops.insert(p->getCrop());
        }
        for (auto it = m.begin(); it != m.end(); ++it) {
            const Farmer* f = db.farmers.findById(it->first);
            out << it->first << "  " << left << setw(18) << (f ? f->getName() : "(unknown)")
                << " lots " << it->second.lots << " | supplied " << qty(it->second.harvested)
                << " | sold " << qty(it->second.sold) << " | crops: ";
            for (auto c = it->second.crops.begin(); c != it->second.crops.end(); ++c)
                out << (c == it->second.crops.begin() ? "" : ", ") << *c;
            out << "\n";
        }
    }

    
    static void buyerOrders(const Database& db, const string& buyerId, ostream& out) {
        out << "\n========================= BUYER ORDERS " << (buyerId.empty() ? "(all)" : "(" + buyerId + ")") << " =========================\n";
        vector<const Order*> sel;
        for (const Order& o : db.orders.all())
            if (buyerId.empty() || o.getBuyerId() == buyerId) sel.push_back(&o);
        if (sel.empty()) { empty(out); return; }
        for (const Order* o : sel) out << *o;
        out << line() << "Orders: " << sel.size();
        for (int s = 0; s < 5; ++s) {
            long n = count_if(sel.begin(), sel.end(), [s](const Order* o) { return static_cast<int>(o->getStatus()) == s; });
            if (n) out << "   " << STATUS_NAMES[s] << ": " << n;
        }
        out << "\n";
    }

    
    static double cumulativeRevenue(const vector<Invoice>& v, size_t n) {   // RECURSION
        if (n == 0) return 0.0;
        return v[n - 1].total + cumulativeRevenue(v, n - 1);
    }
    static void revenue(const Database& db, ostream& out) {
        out << "\n============================ REVENUE ============================\n";
        const vector<Invoice>& v = db.invoices.all();
        if (v.empty()) { empty(out); return; }
        double billed = cumulativeRevenue(v, v.size());
        double collected = 0;
        for (const Invoice& inv : v) collected += inv.paid;
        auto big = max_element(v.begin(), v.end(), [](const Invoice& a, const Invoice& b) { return a.total < b.total; });
        out << "  Invoices          : " << v.size() << "\n"
            << "  Total billed      : " << money(billed) << "\n"
            << "  Payments received : " << money(collected) << "\n"
            << "  Outstanding       : " << money(round2(billed - collected)) << "\n"
            << "  Largest invoice   : " << big->id << " (" << money(big->total) << ")\n";
    }

    
    static void lotsWhere(const Database& db, bool (*pred)(const Lot&), const string& title, ostream& out) {
        out << "\n=== " << title << " ===\n";
        vector<Lot> sel = filterItems<Lot>(db.lots.all(), pred);      // function pointer filter
        if (sel.empty()) { empty(out); return; }
        for (const Lot& l : sel) out << l << "\n";
    }
    static void pendingOrders(const Database& db, ostream& out) {
        out << "\n=== PENDING ORDERS ===\n";
        vector<Order> sel = filterItems<Order>(db.orders.all(), isPending);
        if (sel.empty()) { empty(out); return; }
        for (const Order& o : sel) out << o;
    }
    static void overdue(const Database& db, const string& asOf, ostream& out) {
        out << "\n=== OVERDUE INVOICES (unpaid > " << PAYMENT_DUE_DAYS << " days, as of " << asOf << ") ===\n";
        int n = 0;
        for (const Invoice& inv : db.invoices.all())
            if (inv.isOverdue(asOf)) { inv.display(out); ++n; }
        if (n == 0) empty(out);
    }

    
    static void sortedProduce(const Database& db, int field, ostream& out) {
        bool (*cmps[3])(const Produce&, const Produce&) = {byProduceName, byProducePrice, byProduceHarvest};
        out << "\n=== PRODUCE SORTED ===\n";
        vector<Produce> v = db.produce.all();
        if (v.empty()) { empty(out); return; }
        sortBy<Produce>(v, cmps[field]);
        for (const Produce& p : v) p.display(out);
    }
    static void sortedLots(const Database& db, int field, ostream& out) {
        bool (*cmps[3])(const Lot&, const Lot&) = {byLotId, byLotAvailable, byLotHarvested};
        out << "\n=== LOTS SORTED ===\n";
        vector<Lot> v = db.lots.all();
        if (v.empty()) { empty(out); return; }
        sortBy<Lot>(v, cmps[field]);
        for (const Lot& l : v) out << l << "\n";
    }
    static void produceByGrade(const Database& db, char grade, ostream& out) {
        out << "\n=== PRODUCE OF GRADE " << grade << " ===\n";
        int n = 0;
        for (const Produce& p : db.produce.all()) if (p.getGrade() == grade) { p.display(out); ++n; }
        if (!n) empty(out);
    }
    static void ordersByStatus(const Database& db, int status, ostream& out) {
        out << "\n=== ORDERS WITH STATUS " << STATUS_NAMES[status] << " ===\n";
        int n = 0;
        for (const Order& o : db.orders.all())
            if (static_cast<int>(o.getStatus()) == status) { out << o; ++n; }
        if (!n) empty(out);
    }
};

#endif
