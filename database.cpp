#ifndef DATABASE_CPP
#define DATABASE_CPP

#include "farmer.cpp"
#include "buyer.cpp"
#include "produce.cpp"
#include "lot.cpp"
#include "order.cpp"

#include "invoice.cpp"

struct Database {
    Repository<Farmer>  farmers;
    Repository<Buyer>   buyers;
    Repository<Produce> produce;
    Repository<Lot>     lots;
    Repository<Order>   orders;
    Repository<Invoice> invoices;
    queue<string> pendingQueue;     
    stack<string> history;         

   
    void note(const string& msg) {
        history.push(msg);
        ofstream log(DATA_DIR + "activity.log", ios::app);
        if (log) log << today() << "  " << msg << "\n";     
    }

    // ---- polymorphism: base-class pointer to either a Farmer or a Buyer ---
    Person* findPerson(const string& id) {
        if (Farmer* f = farmers.findById(id)) return f;
        if (Buyer* b = buyers.findById(id)) return b;
        return nullptr;
    }
    vector<Person*> allPersons() {
        vector<Person*> v;
        for (Farmer& f : farmers.all()) v.push_back(&f);
        for (Buyer& b : buyers.all()) v.push_back(&b);
        return v;
    }

    
    double storedFrom(size_t i) const {             
        const vector<Lot>& v = lots.all();
        if (i >= v.size()) return 0.0;
        return v[i].getAvailable() + v[i].getReserved() + storedFrom(i + 1);
    }
    void addLot(const Lot& lot) {
        if (!farmers.findById(lot.getFarmerId()))
            throw NotFoundError("Farmer '" + lot.getFarmerId() + "' is not registered.");
        if (!produce.findById(lot.getProduceId()))
            throw NotFoundError("Produce '" + lot.getProduceId() + "' is not in the catalogue.");
        if (storedFrom(0) + lot.getHarvested() > WAREHOUSE_CAPACITY + 1e-9)
            throw StockError("Warehouse capacity " + qty(WAREHOUSE_CAPACITY) + " would be exceeded (currently stored " +
                             qty(storedFrom(0)) + ").");
        lots.add(lot);
    }
    int countInconsistentLots() const {
        return (int)count_if(lots.all().begin(), lots.all().end(), [](const Lot& l) { return !l.isConsistent(); });
    }

    
    string placeOrder(const string& buyerId, const string& date, const vector<pair<string, double>>& request) {
        if (!buyers.findById(buyerId)) throw NotFoundError("Buyer '" + buyerId + "' is not registered.");
        requireDate("Order date", date);
        if (request.empty()) throw ValidationError("An order needs at least one item.");

        Order ord("TEMP", buyerId, date);          
        vector<pair<Lot*, double>> held;            
        try {
            for (const auto& r : request) {
                Lot* lot = lots.findById(r.first);
                if (!lot) throw NotFoundError("Lot '" + r.first + "' does not exist.");
                Produce* pr = produce.findById(lot->getProduceId());
                if (!pr) throw NotFoundError("Produce '" + lot->getProduceId() + "' is missing from the catalogue.");
                requireRange("Order quantity", r.second, 0.01, MAX_ORDER_QTY);
                lot->reserve(r.second);             
                held.push_back({lot, r.second});
                ord += OrderItem(lot->getId(), pr->getId(), r.second, pr->getPrice());
            }
        } catch (const AppError& e) {
            for (auto& h : held) h.first->release(h.second);     
            note(string("Order rejected, stock restored: ") + e.what());
            throw;                                               
        }
        ord.setId(freshId(orders));
        string id = ord.getId();
        orders.add(ord);
        pendingQueue.push(id);
        note("Order placed " + id + " for buyer " + buyerId);
        return id;
    }

    Invoice* invoiceForOrder(const string& orderId) {
        for (Invoice& inv : invoices.all()) if (inv.getOrderId() == orderId) return &inv;
        return nullptr;
    }

    string confirmOrder(const string& orderId, const string& date) {
        Order& o = orders.get(orderId);
        Buyer& b = buyers.get(o.getBuyerId());
        requireDate("Invoice date", date);
        o.changeStatus(OrderStatus::CONFIRMED);      
        string invId = freshId(invoices);
        invoices.add(Invoice(invId, o.getId(), b.getId(), date, o.total(), b.discountRate()));
        note("Order " + orderId + " confirmed, invoice " + invId);
        return invId;
    }

    int processQueue(const string& date) {           
        int done = 0;
        while (!pendingQueue.empty()) {
            string id = pendingQueue.front();
            pendingQueue.pop();
            Order* o = orders.findById(id);
            if (o && o->getStatus() == OrderStatus::PENDING) {
                string inv = confirmOrder(id, date);
                cout << "  Processed order " << id << " -> invoice " << inv << "\n";
                ++done;
            }
        }
        return done;
    }

    void cancelOrder(const string& orderId) {
        Order& o = orders.get(orderId);
        if (o.getStatus() != OrderStatus::PENDING)
            throw ValidationError("Only PENDING orders can be cancelled (order " + orderId + " is " + o.statusName() + ").");
        o.changeStatus(OrderStatus::CANCELLED);
        for (int i = 0; i < o.itemCount(); ++i) {    
            const OrderItem& it = o.item(i);
            if (Lot* l = lots.findById(it.lotId)) l->release(it.qty);
        }
        note("Order " + orderId + " cancelled, stock restored");
    }

    void dispatchOrder(const string& orderId, const string& vehicle, const string& address, const string& date) {
        Order& o = orders.get(orderId);
        Invoice* inv = invoiceForOrder(orderId);
        if (!o.canMoveTo(OrderStatus::DISPATCHED) || !inv)
            throw ValidationError("Only CONFIRMED orders can be dispatched (order " + orderId + " is " + o.statusName() + ").");
        inv->setDispatch(vehicle, address, date);    
        o.changeStatus(OrderStatus::DISPATCHED);
        for (int i = 0; i < o.itemCount(); ++i) {
            const OrderItem& it = o.item(i);
            lots.get(it.lotId).commitSale(it.qty);  
        }
        note("Order " + orderId + " dispatched");
    }

    void deliverOrder(const string& orderId, const string& date) {
        Order& o = orders.get(orderId);
        Invoice* inv = invoiceForOrder(orderId);
        if (!o.canMoveTo(OrderStatus::DELIVERED) || !inv)
            throw ValidationError("Only DISPATCHED orders can be delivered (order " + orderId + " is " + o.statusName() + ").");
        inv->markDelivered(date);
        o.changeStatus(OrderStatus::DELIVERED);
        note("Order " + orderId + " delivered");
    }

    void recordPayment(const string& invoiceId, const string& date, double amount, const string& mode) {
        Invoice& inv = invoices.get(invoiceId);
        inv.recordPayment(date, amount, mode);
        note("Payment " + money(amount) + " on " + invoiceId);
    }

    void rebuildQueue() {                            
        pendingQueue = queue<string>();
        vector<const Order*> pend;
        for (const Order& o : orders.all()) if (o.getStatus() == OrderStatus::PENDING) pend.push_back(&o);
        sort(pend.begin(), pend.end(), [](const Order* a, const Order* b) {
            return a->getDate() != b->getDate() ? a->getDate() < b->getDate() : a->getId() < b->getId();
        });
        for (const Order* o : pend) pendingQueue.push(o->getId());
    }
};

#endif
