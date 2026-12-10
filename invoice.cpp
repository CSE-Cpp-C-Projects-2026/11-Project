#ifndef INVOICE_CPP
#define INVOICE_CPP

#include "Order.cpp"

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
    static int nextSeq;
    friend class Report;

    static string normalizeMode(const string& m) {
        static const char* modes[3] = {"Cash", "UPI", "Bank"};
        for (int i = 0; i < 3; ++i)
            if (toLower(trim(m)) == toLower(modes[i])) return modes[i];
        throw ValidationError("Payment mode must be Cash, UPI or Bank.");
    }
public:
    Invoice() : id(), orderId(), buyerId(), invoiceDate(), subtotal(0), discount(0), tax(0), fee(0), total(0), paid(0) {}
    Invoice(const string& id_, const string& order, const string& buyer, const string& date,
            double sub, double discountRate)
        : id(id_), orderId(order), buyerId(buyer), invoiceDate(date),
          subtotal(round2(sub)), discount(0), tax(0), fee(0), total(0), paid(0) {
        requireId(id);
        requireDate("Invoice date", invoiceDate);
        requireRange("Subtotal", subtotal, 0.01, 100000000.0);
        // Charges are chosen/calculated through function pointers
        ChargeFn discountFn = discountRate > 0 ? percentCharge : noCharge;
        ChargeFn feeFn = (subtotal >= FREE_DELIVERY_ABOVE) ? noCharge : flatCharge;
        discount = round2(discountFn(subtotal, discountRate));
        double taxable = subtotal - discount;
        tax = round2(percentCharge(taxable, GST_RATE));
        fee = round2(feeFn(subtotal, DELIVERY_FEE));
        total = round2(taxable + tax + fee);
    }

    const string& getId() const { return id; }
    const string& getOrderId() const { return orderId; }
    const string& getBuyerId() const { return buyerId; }
    const string& getDate() const { return invoiceDate; }
    double getSubtotal() const { return subtotal; }
    double getTotal() const { return total; }
    double getPaid() const { return paid; }
    double balance() const { return round2(total - paid); }
    const list<Payment>& getPayments() const { return payments; }
    const string& getVehicle() const { return vehicleNo; }
    bool isDispatched() const { return !dispatchDate.empty(); }
    string paymentStatus() const {
        if (balance() <= 0.0) return "PAID";
        return paid > 0 ? "PARTIAL" : "UNPAID";
    }
    bool isOverdue(const string& asOf) const {
        return balance() > 0.0 && daysBetween(invoiceDate, asOf) > PAYMENT_DUE_DAYS;
    }

    void recordPayment(const string& date, double amount, const string& mode) {
        requireDate("Payment date", date);
        string m = normalizeMode(mode);
        if (balance() <= 0.0) throw ValidationError("Invoice " + id + " is already fully paid.");
        requireRange("Payment amount", amount, 0.01, 100000000.0);
        if (amount > balance() + 1e-9)
            throw ValidationError("Payment " + money(amount) + " exceeds outstanding balance " + money(balance()) + ".");
        payments.push_back(Payment{date, round2(amount), m});
        paid = round2(paid + amount);
    }
    Invoice& operator+=(const Payment& p) { recordPayment(p.date, p.amount, p.mode); return *this; }

    void setDispatch(const string& vehicle, const string& address, const string& date) {
        requireText("Vehicle number", vehicle);
        requireText("Delivery address", address);
        requireDate("Dispatch date", date);
        vehicleNo = trim(vehicle); deliveryAddress = trim(address); dispatchDate = date;
    }
    void markDelivered(const string& date) {
        requireDate("Delivery date", date);
        if (dispatchDate.empty()) throw ValidationError("Cannot deliver an order that was not dispatched.");
        deliveredDate = date;
    }

    void display(ostream& out = cout) const {
        out << left << setw(7) << id << "| Order " << setw(6) << orderId << "| Buyer " << setw(6) << buyerId
            << "| " << invoiceDate << " | Total " << setw(12) << money(total) << "| Paid " << setw(12) << money(paid)
            << "| Due " << setw(12) << money(balance()) << "| " << paymentStatus() << "\n";
    }
    void displayFull(const Order& ord, const string& buyerName, ostream& out = cout) const {
        out << "-------------------------------------------------------------\n"
            << " INVOICE " << id << "          Date: " << invoiceDate << "\n"
            << " Order: " << orderId << "   Buyer: " << buyerId << " (" << buyerName << ")\n"
            << "-------------------------------------------------------------\n";
        for (int i = 0; i < ord.itemCount(); ++i) {
            const OrderItem& it = ord.item(i);
            out << "  Lot " << it.lotId << " (" << it.produceId << ")  " << qty(it.qty) << " x "
                << money(it.unitPrice) << " = " << money(it.amount()) << "\n";
        }
        out << "-------------------------------------------------------------\n"
            << "  Subtotal        : " << money(subtotal) << "\n"
            << "  Discount        : -" << money(discount) << "\n"
            << "  GST (" << GST_RATE << "%)       : " << money(tax) << "\n"
            << "  Delivery fee    : " << money(fee) << "\n"
            << "  TOTAL           : " << money(total) << "\n"
            << "  Paid            : " << money(paid) << "\n"
            << "  Outstanding     : " << money(balance()) << "   [" << paymentStatus() << "]\n";
        for (auto it = payments.begin(); it != payments.end(); ++it)
            out << "    payment " << it->date << "  " << money(it->amount) << "  (" << it->mode << ")\n";
        if (!dispatchDate.empty())
            out << "  Dispatched      : " << dispatchDate << " by vehicle " << vehicleNo << " to " << deliveryAddress << "\n";
        if (!deliveredDate.empty()) out << "  Delivered       : " << deliveredDate << "\n";
        out << "-------------------------------------------------------------\n";
    }
    void exportText(const string& path, const Order& ord, const string& buyerName) const {   // text file
        ofstream f(path);
        if (!f) throw FileError("Cannot create file '" + path + "'.");
        displayFull(ord, buyerName, f);
        if (!f) throw FileError("Failed while writing '" + path + "'.");
    }

    void serialize(ostream& o) const {
        writeStr(o, id); writeStr(o, orderId); writeStr(o, buyerId); writeStr(o, invoiceDate);
        writePod<double>(o, subtotal); writePod<double>(o, discount); writePod<double>(o, tax);
        writePod<double>(o, fee); writePod<double>(o, total); writePod<double>(o, paid);
        writePod<int>(o, static_cast<int>(payments.size()));
        for (const Payment& p : payments) { writeStr(o, p.date); writePod<double>(o, p.amount); writeStr(o, p.mode); }
        writeStr(o, vehicleNo); writeStr(o, deliveryAddress); writeStr(o, dispatchDate); writeStr(o, deliveredDate);
    }
    void deserialize(istream& i) {
        id = readStr(i); orderId = readStr(i); buyerId = readStr(i); invoiceDate = readStr(i);
        subtotal = readPod<double>(i); discount = readPod<double>(i); tax = readPod<double>(i);
        fee = readPod<double>(i); total = readPod<double>(i); paid = readPod<double>(i);
        int n = readPod<int>(i);
        if (n < 0 || n > 100000) throw FileError("Corrupt payment count in data file.");
        payments.clear();
        for (int k = 0; k < n; ++k) {
            Payment p;
            p.date = readStr(i); p.amount = readPod<double>(i); p.mode = readStr(i);
            payments.push_back(p);
        }
        vehicleNo = readStr(i); deliveryAddress = readStr(i); dispatchDate = readStr(i); deliveredDate = readStr(i);
    }

    static string generateId() { return makeId('I', nextSeq++); }
    static void syncSeq(const string& id) {
        int n = numericSuffix(id, 'I');
        if (n >= nextSeq) nextSeq = n + 1;
    }
};
int Invoice::nextSeq = 1;

#endif