#ifndef ORDER_CPP
#define ORDER_CPP

#include "Utils.cpp"

enum class OrderStatus { PENDING = 0, CONFIRMED, DISPATCHED, DELIVERED, CANCELLED };
const char* const STATUS_NAMES[5] = {"PENDING", "CONFIRMED", "DISPATCHED", "DELIVERED", "CANCELLED"};

struct OrderItem {                      
    string lotId, produceId;
    double qty, unitPrice;
    OrderItem() : lotId(), produceId(), qty(0), unitPrice(0) {}
    OrderItem(const string& l, const string& p, double q, double price)
        : lotId(l), produceId(p), qty(q), unitPrice(price) {}
    double amount() const { return qty * unitPrice; }
};

class Order {
    string id, buyerId, orderDate;
    OrderStatus status;
    OrderItem* items;                    
    int count, capacity;
    static int nextSeq;
    static const bool allowed[5][5];     

    void grow() {
        int newCap = capacity == 0 ? 2 : capacity * 2;
        OrderItem* bigger = new OrderItem[newCap];
        for (int i = 0; i < count; ++i) *(bigger + i) = *(items + i);   
        delete[] items;
        items = bigger; capacity = newCap;
    }
    void append(const OrderItem& it) {
        if (count == capacity) grow();
        *(items + count) = it;
        ++count;
    }
    double sumFrom(int idx) const {     
        if (idx >= count) return 0.0;
        return (items + idx)->amount() + sumFrom(idx + 1);
    }
    friend ostream& operator<<(ostream& out, const Order& o);
public:
    Order() : id(), buyerId(), orderDate(), status(OrderStatus::PENDING), items(nullptr), count(0), capacity(0) {}
    Order(const string& id_, const string& buyer, const string& date)
        : id(id_), buyerId(buyer), orderDate(date), status(OrderStatus::PENDING), items(nullptr), count(0), capacity(0) {
        requireId(id);
        requireText("Buyer ID", buyerId);
        requireDate("Order date", orderDate);
    }
    Order(const Order& o)               
        : id(o.id), buyerId(o.buyerId), orderDate(o.orderDate), status(o.status),
          items(nullptr), count(0), capacity(0) {
        if (o.capacity > 0) {
            items = new OrderItem[o.capacity];
            capacity = o.capacity;
            for (int i = 0; i < o.count; ++i) append(*(o.items + i));
        }
    }
    Order& operator=(const Order& o) {
        if (this == &o) return *this;    
        Order tmp(o);
        swap(id, tmp.id); swap(buyerId, tmp.buyerId); swap(orderDate, tmp.orderDate);
        swap(status, tmp.status); swap(items, tmp.items); swap(count, tmp.count); swap(capacity, tmp.capacity);
        return *this;
    }
    ~Order() { delete[] items; }

    const string& getId() const { return id; }
    Order& setId(const string& v) { requireId(v); id = v; return *this; }
    const string& getBuyerId() const { return buyerId; }
    const string& getDate() const { return orderDate; }
    OrderStatus getStatus() const { return status; }
    string statusName() const { return STATUS_NAMES[static_cast<int>(status)]; }
    int itemCount() const { return count; }
    const OrderItem& item(int i) const {
        if (i < 0 || i >= count) throw out_of_range("Order item index out of range");
        return *(items + i);
    }
    double total() const { return round2(sumFrom(0)); }

    void addItem(const OrderItem& it) {
        requireRange("Order quantity", it.qty, 0.01, MAX_ORDER_QTY);
        for (int i = 0; i < count; ++i) {                      
            OrderItem* p = items + i;
            if (p->lotId == it.lotId) { p->qty += it.qty; return; }
        }
        append(it);
    }
    Order& operator+=(const OrderItem& it) { addItem(it); return *this; }   
    bool canMoveTo(OrderStatus ns) const { return allowed[static_cast<int>(status)][static_cast<int>(ns)]; }
    void changeStatus(OrderStatus ns) {
        if (!canMoveTo(ns))
            throw ValidationError(string("Invalid status change: ") + STATUS_NAMES[static_cast<int>(status)] +
                                  " -> " + STATUS_NAMES[static_cast<int>(ns)] + ".");
        status = ns;
    }

    void serialize(ostream& o) const {
        writeStr(o, id); writeStr(o, buyerId); writeStr(o, orderDate);
        writePod<int>(o, static_cast<int>(status));
        writePod<int>(o, count);
        for (int i = 0; i < count; ++i) {
            const OrderItem* p = items + i;
            writeStr(o, p->lotId); writeStr(o, p->produceId);
            writePod<double>(o, p->qty); writePod<double>(o, p->unitPrice);
        }
    }
    void deserialize(istream& in) {
        id = readStr(in); buyerId = readStr(in); orderDate = readStr(in);
        int st = readPod<int>(in);
        if (st < 0 || st > 4) throw FileError("Corrupt order status in data file.");
        status = static_cast<OrderStatus>(st);
        int n = readPod<int>(in);
        if (n < 0 || n > 10000) throw FileError("Corrupt order item count in data file.");
        delete[] items; items = nullptr; count = capacity = 0;
        for (int i = 0; i < n; ++i) {
            OrderItem it;
            it.lotId = readStr(in); it.produceId = readStr(in);
            it.qty = readPod<double>(in); it.unitPrice = readPod<double>(in);
            append(it);
        }
    }

    static string generateId() { return makeId('O', nextSeq++); }
    static void syncSeq(const string& id) {
        int n = numericSuffix(id, 'O');
        if (n >= nextSeq) nextSeq = n + 1;
    }
};
int Order::nextSeq = 1;

const bool Order::allowed[5][5] = { {false, true,  false, false, true },    
                                    {false, false, true,  false, false},   
                                    {false, false, false, true,  false},    
                                    {false, false, false, false, false},    
                                    {false, false, false, false, false} };  

ostream& operator<<(ostream& out, const Order& o) {
    out << left << setw(7) << o.id << "| Buyer " << setw(6) << o.buyerId << "| " << o.orderDate
        << " | " << setw(10) << o.statusName() << "| Total " << money(o.total()) << "\n";
    for (int i = 0; i < o.count; ++i) {
        const OrderItem* p = o.items + i;
        out << "        - Lot " << p->lotId << " (" << p->produceId << ")  qty " << qty(p->qty)
            << " x " << money(p->unitPrice) << " = " << money(p->amount()) << "\n";
    }
    return out;
}

#endif