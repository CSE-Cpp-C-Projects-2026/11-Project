#include "Report.cpp"
#include "FileStore.cpp"


static int showMenu(const string& title, const vector<string>& options) {
    cout << "\n=== " << title << " ===\n";
    for (size_t i = 0; i < options.size(); ++i) cout << "  " << i + 1 << ". " << options[i] << "\n";
    cout << "  0. Back / Exit\n";
    try {
        int c = readInt("Enter choice: ");
        if (c < 0 || c > (int)options.size()) {
            cout << "  [Error] Invalid menu option " << c << ". Please choose 0-" << options.size() << ".\n";
            return -1;
        }
        return c;
    } catch (const ValidationError& e) {
        cout << "  [Error] Invalid menu option. " << e.what() << "\n";
        return -1;
    }
}

static void guarded(const function<void()>& action) {
    try {
        action();
    } catch (const AppError& e) {
        cout << "  [Error] " << e.what() << "\n";
    } catch (const exception& e) {                
        cout << "  [Unexpected error] " << e.what() << "\n";
    }
}

static string askKeep(const string& label, const string& current) {
    string s = readLine("  " + label + " [" + current + "] (Enter = keep): ");
    return s.empty() ? current : s;
}
static string askDate(const string& label) {
    string d = readLine(label + " (YYYY-MM-DD, Enter = today): ");
    return d.empty() ? today() : d;
}
static string askId(const string& label) { return toUpper(readLine(label)); }

static void runReport(const function<void(ostream&)>& report) {
    report(cout);
    string a = readLine("\nExport this report to a text file? (y/N): ");
    if (toLower(a) == "y") {
        string fn = DATA_DIR + "report_" + today() + ".txt";
        ofstream f(fn);
        if (!f) throw FileError("Cannot create '" + fn + "'.");
        report(f);
        cout << "  Report saved to " << fn << "\n";
    }
}


static void addFarmer(Database& db) {
    string id = askId("Farmer ID (Enter = auto-generate): ");
    if (id.empty()) id = freshId(db.farmers);
    else if (db.farmers.findById(id)) throw DuplicateError("Farmer ID '" + id + "' already exists.");
    string name = readLine("Name: "), phone = readLine("Phone (10 digits): ");
    string loc = readLine("Village / location: "), cert = readLine("Organic certification ref: ");
    db.farmers.add(Farmer(id, name, phone, loc, cert));
    db.note("Farmer added " + id);
    cout << "  Farmer saved with ID " << id << ".\n";
}
static void modifyFarmer(Database& db) {
    Farmer& f = db.farmers.get(askId("Farmer ID to modify: "));
    Farmer tmp = f;                                 
    tmp.setName(askKeep("Name", f.getName())).setPhone(askKeep("Phone", f.getPhone()))
       .setLocation(askKeep("Location", f.getLocation()));
    tmp.setCertRef(askKeep("Certification", f.getCertRef()));
    f = tmp;
    db.note("Farmer modified " + f.getId());
    cout << "  Farmer updated.\n";
}
static void searchFarmerById(Database& db) {
    const Farmer* f = db.farmers.findById(askId("Farmer ID: "));
    if (!f) { cout << "  Farmer not found.\n"; return; }
    f->display();
}
static void searchByName(Database& db, bool farmers) {
    string part = readLine("Name contains: ");
    requireText("Search text", part);
    vector<Person*> all = db.allPersons();
    int n = 0;
    for (Person* p : all) {                         
        bool isFarmer = dynamic_cast<Farmer*>(p) != nullptr;
        if (isFarmer == farmers && containsIgnoreCase(p->getName(), part)) { p->display(); ++n; }
    }
    if (!n) cout << "  No matching records found.\n";
}
static void listPersons(Database& db, bool farmers) {
    vector<Person*> list;
    for (Person* p : db.allPersons())
        if ((dynamic_cast<Farmer*>(p) != nullptr) == farmers) list.push_back(p);
    if (list.empty()) { cout << "  No records available.\n"; return; }
    sort(list.begin(), list.end(), [](Person* a, Person* b) { return *a < *b; });   
    for (Person* p : list) p->display();
    cout << "  (" << list.size() << " record(s), sorted by name)\n";
}
static void farmerMenu(Database& db) {
    for (;;) {
        int c = showMenu("FARMERS", {"Add farmer", "Modify farmer", "Search by ID", "Search by name", "Display all (sorted by name)"});
        if (c == 0) return;
        guarded([&] {
            switch (c) {
                case 1: addFarmer(db); break;
                case 2: modifyFarmer(db); break;
                case 3: searchFarmerById(db); break;
                case 4: searchByName(db, true); break;
                case 5: listPersons(db, true); break;
                default: break;
            }
        });
    }
}


static void addBuyer(Database& db) {
    string id = askId("Buyer ID (Enter = auto-generate): ");
    if (id.empty()) id = freshId(db.buyers);
    else if (db.buyers.findById(id)) throw DuplicateError("Buyer ID '" + id + "' already exists.");
    string name = readLine("Name: "), phone = readLine("Phone (10 digits): ");
    string addr = readLine("Address: "), type = readLine("Type (Retail / Wholesale / Restaurant): ");
    db.buyers.add(Buyer(id, name, phone, addr, type));
    db.note("Buyer added " + id);
    cout << "  Buyer saved with ID " << id << ".\n";
}
static void modifyBuyer(Database& db) {
    Buyer& b = db.buyers.get(askId("Buyer ID to modify: "));
    Buyer tmp = b;
    tmp.setName(askKeep("Name", b.getName())).setPhone(askKeep("Phone", b.getPhone()))
       .setLocation(askKeep("Address", b.getLocation()));
    tmp.setType(askKeep("Type", b.getType()));
    b = tmp;
    db.note("Buyer modified " + b.getId());
    cout << "  Buyer updated.\n";
}
static void searchBuyerById(Database& db) {
    const Buyer* b = db.buyers.findById(askId("Buyer ID: "));
    if (!b) { cout << "  Buyer not found.\n"; return; }
    b->display();
}
static void buyerMenu(Database& db) {
    for (;;) {
        int c = showMenu("BUYERS", {"Add buyer", "Modify buyer", "Search by ID", "Search by name", "Display all (sorted by name)"});
        if (c == 0) return;
        guarded([&] {
            switch (c) {
                case 1: addBuyer(db); break;
                case 2: modifyBuyer(db); break;
                case 3: searchBuyerById(db); break;
                case 4: searchByName(db, false); break;
                case 5: listPersons(db, false); break;
                default: break;
            }
        });
    }
}


static void addProduce(Database& db) {
    string id = askId("Produce ID (Enter = auto-generate): ");
    if (id.empty()) id = freshId(db.produce);
    else if (db.produce.findById(id)) throw DuplicateError("Produce ID '" + id + "' already exists.");
    string crop = readLine("Crop name: "), cert = readLine("Organic certification ref: ");
    string g = readLine("Grade (A/B/C): ");
    string unit = readLine("Unit (kg/dozen/bunch/litre): ");
    string date = readLine("Harvest date (YYYY-MM-DD): ");
    double price = readDouble("Price per unit: ");
    requireText("Grade", g);
    db.produce.add(Produce(id, crop, cert, g[0], unit, date, price));
    db.note("Produce added " + id);
    cout << "  Produce saved with ID " << id << ".\n";
}
static void modifyProduce(Database& db) {
    Produce& p = db.produce.get(askId("Produce ID to modify: "));
    Produce tmp = p;
    tmp.setCrop(askKeep("Crop", p.getCrop())).setCertRef(askKeep("Certification", p.getCertRef()));
    string g = askKeep("Grade", string(1, p.getGrade()));
    tmp.setGrade(g[0]);
    tmp.setUnit(askKeep("Unit", p.getUnit())).setHarvestDate(askKeep("Harvest date", p.getHarvestDate()));
    string pr = askKeep("Price", qty(p.getPrice()));
    try { tmp.setPrice(stod(pr)); } catch (const invalid_argument&) { throw ValidationError("'" + pr + "' is not a valid price."); }
    p = tmp;
    db.note("Produce modified " + p.getId());
    cout << "  Produce updated.\n";
}
static void searchProduce(Database& db) {
    int how = showMenu("SEARCH PRODUCE", {"By ID", "By crop name", "By grade"});
    if (how == 1) {
        const Produce* p = db.produce.findById(askId("Produce ID: "));
        if (!p) cout << "  Produce not found.\n"; else p->display();
    } else if (how == 2) {
        string part = readLine("Crop name contains: ");
        requireText("Search text", part);
        int n = 0;
        for (const Produce& p : db.produce.all()) if (containsIgnoreCase(p.getCrop(), part)) { p.display(); ++n; }
        if (!n) cout << "  No matching records found.\n";
    } else if (how == 3) {
        string g = toUpper(readLine("Grade (A/B/C): "));
        requireText("Grade", g);
        Report::produceByGrade(db, g[0], cout);
    }
}
static void produceMenu(Database& db) {
    for (;;) {
        int c = showMenu("PRODUCE CATALOGUE", {"Add produce", "Modify produce", "Update price only", "Search / filter",
                                               "Display all", "Sort by name", "Sort by price", "Sort by harvest date"});
        if (c == 0) return;
        guarded([&] {
            switch (c) {
                case 1: addProduce(db); break;
                case 2: modifyProduce(db); break;
                case 3: {
                    Produce& p = db.produce.get(askId("Produce ID: "));
                    p.setPrice(readDouble("New price: "));
                    db.note("Price updated " + p.getId());
                    cout << "  Price updated to " << money(p.getPrice()) << ".\n";
                    break;
                }
                case 4: searchProduce(db); break;
                case 5:
                    if (db.produce.empty()) cout << "  No produce in the catalogue.\n";
                    for (const Produce& p : db.produce.all()) p.display();
                    break;
                case 6: Report::sortedProduce(db, 0, cout); break;
                case 7: Report::sortedProduce(db, 1, cout); break;
                case 8: Report::sortedProduce(db, 2, cout); break;
                default: break;
            }
        });
    }
}


static void addLotMenu(Database& db) {
    string id = askId("Lot ID (Enter = auto-generate): ");
    if (id.empty()) id = freshId(db.lots);
    else if (db.lots.findById(id)) throw DuplicateError("Lot ID '" + id + "' already exists.");
    string prod = askId("Produce ID: "), farmer = askId("Farmer ID: ");
    string date = askDate("Lot (harvest) date");
    double q = readDouble("Harvested quantity: ");
    db.addLot(Lot(id, prod, farmer, date, q));
    db.note("Lot added " + id);
    cout << "  Lot saved with ID " << id << ".\n";
}
static void inventoryMenu(Database& db) {
    for (;;) {
        int c = showMenu("LOT-WISE INVENTORY", {"Add lot", "Add more harvest to a lot", "Write off spoiled stock", "Search lot by ID",
                                                "Display all lots", "Sort by lot ID", "Sort by available qty", "Sort by harvested qty",
                                                "Verify inventory consistency"});
        if (c == 0) return;
        guarded([&] {
            switch (c) {
                case 1: addLotMenu(db); break;
                case 2: {
                    Lot& l = db.lots.get(askId("Lot ID: "));
                    double q = readDouble("Additional harvested quantity: ");
                    if (db.storedFrom(0) + q > WAREHOUSE_CAPACITY + 1e-9)
                        throw StockError("Warehouse capacity " + qty(WAREHOUSE_CAPACITY) + " would be exceeded.");
                    l += q;                                  // Lot::operator+=
                    db.note("Harvest added to lot " + l.getId());
                    cout << "  " << l << "\n";
                    break;
                }
                case 3: {
                    Lot& l = db.lots.get(askId("Lot ID: "));
                    l.writeOff(readDouble("Quantity spoiled: "));
                    db.note("Write-off on lot " + l.getId());
                    cout << "  " << l << "\n";
                    break;
                }
                case 4: {
                    const Lot* l = db.lots.findById(askId("Lot ID: "));
                    if (!l) cout << "  Lot not found.\n"; else cout << "  " << *l << "\n";
                    break;
                }
                case 5:
                    if (db.lots.empty()) cout << "  No lots recorded.\n";
                    for (const Lot& l : db.lots.all()) cout << "  " << l << "\n";
                    break;
                case 6: Report::sortedLots(db, 0, cout); break;
                case 7: Report::sortedLots(db, 1, cout); break;
                case 8: Report::sortedLots(db, 2, cout); break;
                case 9: {
                    int bad = db.countInconsistentLots();
                    cout << (bad == 0 ? "  All lots are consistent (harvested = available + reserved + sold).\n"
                                      : "  WARNING: " + to_string(bad) + " lot(s) are inconsistent!\n");
                    break;
                }
                default: break;
            }
        });
    }
}


static void placeOrderMenu(Database& db) {
    string buyer = askId("Buyer ID: ");
    if (!db.buyers.findById(buyer)) throw NotFoundError("Buyer '" + buyer + "' is not registered.");
    string date = askDate("Order date");
    vector<pair<string, double>> req;
    for (;;) {
        string lot = askId("  Lot ID: ");
        double q = readDouble("  Quantity: ");
        req.push_back({lot, q});
        if (toLower(readLine("  Add another item? (y/N): ")) != "y") break;
    }
    string id = db.placeOrder(buyer, date, req);
    cout << "  Order " << id << " placed (PENDING). Stock reserved.\n";
    cout << db.orders.get(id);
}
static void orderMenu(Database& db) {
    for (;;) {
        int c = showMenu("ORDERS", {"Place order", "Search order by ID", "Display all orders", "Filter orders by status",
                                    "Confirm one order (creates invoice)", "Process ALL pending orders (FIFO queue)",
                                    "Cancel pending order", "Dispatch order", "Mark order delivered"});
        if (c == 0) return;
        guarded([&] {
            switch (c) {
                case 1: placeOrderMenu(db); break;
                case 2: {
                    const Order* o = db.orders.findById(askId("Order ID: "));
                    if (!o) cout << "  Order not found.\n"; else cout << "  " << *o;
                    break;
                }
                case 3: Report::buyerOrders(db, "", cout); break;
                case 4: {
                    cout << "  0=PENDING 1=CONFIRMED 2=DISPATCHED 3=DELIVERED 4=CANCELLED\n";
                    int s = readInt("  Status number: ");
                    if (s < 0 || s > 4) throw ValidationError("Status number must be 0-4.");
                    Report::ordersByStatus(db, s, cout);
                    break;
                }
                case 5: {
                    string id = askId("Order ID: ");
                    string inv = db.confirmOrder(id, askDate("Invoice date"));
                    cout << "  Order confirmed. Invoice " << inv << " generated.\n";
                    break;
                }
                case 6: {
                    int n = db.processQueue(askDate("Invoice date"));
                    cout << (n ? "  " + to_string(n) + " order(s) processed in arrival order.\n" : "  No pending orders in the queue.\n");
                    break;
                }
                case 7: {
                    string id = askId("Order ID: ");
                    db.cancelOrder(id);
                    cout << "  Order " << id << " cancelled; reserved stock returned to the lots.\n";
                    break;
                }
                case 8: {
                    string id = askId("Order ID: ");
                    string veh = readLine("Vehicle number: "), addr = readLine("Delivery address: ");
                    db.dispatchOrder(id, veh, addr, askDate("Dispatch date"));
                    cout << "  Order " << id << " dispatched. Stock moved from reserved to sold.\n";
                    break;
                }
                case 9: {
                    string id = askId("Order ID: ");
                    db.deliverOrder(id, askDate("Delivery date"));
                    cout << "  Order " << id << " marked DELIVERED.\n";
                    break;
                }
                default: break;
            }
        });
    }
}


static void invoiceMenu(Database& db) {
    for (;;) {
        int c = showMenu("INVOICES & PAYMENTS", {"View invoice (full)", "Display all invoices", "Record payment",
                                                 "Export invoice to text file", "Show unpaid / partially paid invoices"});
        if (c == 0) return;
        guarded([&] {
            switch (c) {
                case 1: case 4: {
                    const Invoice& inv = db.invoices.get(askId("Invoice ID: "));
                    const Order& o = db.orders.get(inv.getOrderId());
                    const Buyer* b = db.buyers.findById(inv.getBuyerId());
                    string bn = b ? b->getName() : "?";
                    if (c == 1) inv.displayFull(o, bn);
                    else {
                        string fn = DATA_DIR + "invoice_" + inv.getId() + ".txt";
                        inv.exportText(fn, o, bn);
                        cout << "  Invoice written to " << fn << "\n";
                    }
                    break;
                }
                case 2:
                    if (db.invoices.empty()) cout << "  No invoices generated yet.\n";
                    for (const Invoice& inv : db.invoices.all()) inv.display();
                    break;
                case 3: {
                    string id = askId("Invoice ID: ");
                    const Invoice& before = db.invoices.get(id);
                    cout << "  Outstanding: " << money(before.balance()) << "\n";
                    string date = askDate("Payment date");
                    double amt = readDouble("Amount paid: ");
                    string mode = readLine("Mode (Cash/UPI/Bank): ");
                    db.recordPayment(id, date, amt, mode);
                    const Invoice& after = db.invoices.get(id);
                    cout << "  Payment recorded. Outstanding now " << money(after.balance()) << " [" << after.paymentStatus() << "]\n";
                    break;
                }
                case 5: {
                    int n = 0;
                    for (const Invoice& inv : db.invoices.all()) if (inv.balance() > 0) { inv.display(); ++n; }
                    if (!n) cout << "  No matching records found.\n";
                    break;
                }
                default: break;
            }
        });
    }
}


static void reportMenu(Database& db) {
    for (;;) {
        int c = showMenu("REPORTS", {"Stock report", "Sales report (date range)", "Farmer-wise supply", "Buyer orders",
                                     "Revenue summary", "Low-stock lots", "Out-of-stock lots", "Pending orders",
                                     "Overdue invoices"});
        if (c == 0) return;
        guarded([&] {
            switch (c) {
                case 1: runReport([&](ostream& o) { Report::stock(db, o); }); break;
                case 2: {
                    string from = readLine("From date (YYYY-MM-DD): "), to = readLine("To date   (YYYY-MM-DD): ");
                    requireDate("From date", from); requireDate("To date", to);
                    if (from > to) throw ValidationError("'From' date must not be after 'To' date.");
                    runReport([&](ostream& o) { Report::sales(db, from, to, o); });
                    break;
                }
                case 3: runReport([&](ostream& o) { Report::farmerSupply(db, o); }); break;
                case 4: {
                    string b = askId("Buyer ID (Enter = all buyers): ");
                    if (!b.empty() && !db.buyers.findById(b)) throw NotFoundError("Buyer '" + b + "' is not registered.");
                    runReport([&](ostream& o) { Report::buyerOrders(db, b, o); });
                    break;
                }
                case 5: runReport([&](ostream& o) { Report::revenue(db, o); }); break;
                case 6: runReport([&](ostream& o) { Report::lotsWhere(db, Report::isLowStock, "LOW-STOCK LOTS (< " + qty(LOW_STOCK_LIMIT) + ")", o); }); break;
                case 7: runReport([&](ostream& o) { Report::lotsWhere(db, Report::isOutOfStock, "OUT-OF-STOCK LOTS", o); }); break;
                case 8: runReport([&](ostream& o) { Report::pendingOrders(db, o); }); break;
                case 9: runReport([&](ostream& o) { Report::overdue(db, today(), o); }); break;
                default: break;
            }
        });
    }
}


static void fileMenu(Database& db) {
    for (;;) {
        int c = showMenu("FILE OPERATIONS", {"Save all data now", "Reload data from files", "Binary save/load self-test",
                                             "Check whether a file exists"});
        if (c == 0) return;
        guarded([&] {
            switch (c) {
                case 1: FileStore::saveAll(db); cout << "  All records saved to '" << DATA_DIR << "'.\n"; break;
                case 2: {
                    int n = FileStore::loadAll(db);
                    cout << "  Loaded " << n << " of 6 data files.\n";
                    break;
                }
                case 3: cout << (FileStore::selfTest() ? "  Self-test PASSED: restored fields match saved fields.\n"
                                                      : "  Self-test FAILED: data mismatch!\n");
                        break;
                case 4: FileStore::checkFile(readLine("File path: ")); break;
                default: break;
            }
        });
    }
}

static void directoryAndActivity(Database& db, bool directory) {
    if (directory) {
        vector<Person*> all = db.allPersons();
        if (all.empty()) { cout << "  No farmers or buyers registered.\n"; return; }
        sort(all.begin(), all.end(), [](Person* a, Person* b) { return *a < *b; });
        for (Person* p : all) p->display();                  m
        cout << "  Registered parties: " << Person::getTotalPersons() << "\n";
    } else {
        stack<string> copy = db.history;                     
        if (copy.empty()) { cout << "  No activity in this session.\n"; return; }
        for (int i = 0; i < 10 && !copy.empty(); ++i) { cout << "  - " << copy.top() << "\n"; copy.pop(); }
    }
}


int main() {
    Database db;
    cout << "==============================================================\n"
         << "  ORGANIC FARM PRODUCE TRADING & INVENTORY MANAGEMENT SYSTEM\n"
         << "==============================================================\n";
    try {
        filesystem::create_directories(DATA_DIR);
        int n = FileStore::loadAll(db);
        cout << (n == 6 ? "  Previous data restored.\n" : "  Started with " + to_string(n) + " of 6 data files loaded (missing files start empty).\n");
    } catch (const exception& e) {
        cout << "  [Startup warning] " << e.what() << "\n";
    }

    try {
        for (;;) {
            int c = showMenu("MAIN MENU", {"Farmers", "Buyers", "Produce catalogue", "Lot-wise inventory", "Orders",
                                           "Invoices & payments", "Reports", "File operations",
                                           "Directory of all farmers & buyers", "Recent activity"});
            if (c == 0) break;
            switch (c) {
                case 1: farmerMenu(db); break;
                case 2: buyerMenu(db); break;
                case 3: produceMenu(db); break;
                case 4: inventoryMenu(db); break;
                case 5: orderMenu(db); break;
                case 6: invoiceMenu(db); break;
                case 7: reportMenu(db); break;
                case 8: fileMenu(db); break;
                case 9: directoryAndActivity(db, true); break;
                case 10: directoryAndActivity(db, false); break;
                default: break;                              
            }
        }
    } catch (const EndOfInput&) {
        cout << "\n  Input closed - saving and exiting.\n";
    }

    try {
        FileStore::saveAll(db);
        cout << "  All data saved. Goodbye!\n";
    } catch (const AppError& e) {
        cout << "  [Error] Could not save data: " << e.what() << "\n";
        return 1;
    }
    return 0;
}