#ifndef FILESTORE_CPP
#define FILESTORE_CPP

#include "Database.cpp"

class FileStore {
    static constexpr uint32_t MAGIC = 0x4F524731;   
    template <typename T> static void saveRepo(const Repository<T>& repo, const string& file) {
        string path = DATA_DIR + file;
        ofstream out(path, ios::binary | ios::trunc);
        if (!out) throw FileError("Cannot open '" + path + "' for writing.");
        writePod<uint32_t>(out, MAGIC);
        writePod<uint32_t>(out, static_cast<uint32_t>(repo.size()));
        for (const T& rec : repo.all()) rec.serialize(out);
        out.flush();
        if (!out) throw FileError("Write error while saving '" + path + "'.");
    }
    template <typename T> static void loadRepo(Repository<T>& repo, const string& file) {
        string path = DATA_DIR + file;
        ifstream in(path, ios::binary);
        if (!in) throw FileError("File '" + path + "' is missing or cannot be opened.");
        if (readPod<uint32_t>(in) != MAGIC) throw FileError("File '" + path + "' is not a valid data file.");
        uint32_t n = readPod<uint32_t>(in);
        if (n > 1000000) throw FileError("File '" + path + "' reports an impossible record count.");
        Repository<T> loaded;
        try {
            for (uint32_t i = 0; i < n; ++i) {
                T rec;
                rec.deserialize(in);
                loaded.add(rec);
            }
        } catch (const AppError& e) {
            throw FileError("File '" + path + "' is damaged: " + e.what());
        }
        repo = loaded;
        for (const T& rec : repo.all()) T::syncSeq(rec.getId());   
    }
public:
    static void saveAll(const Database& db) {
        filesystem::create_directories(DATA_DIR);
        saveRepo(db.farmers, "farmers.dat");
        saveRepo(db.buyers, "buyers.dat");
        saveRepo(db.produce, "produce.dat");
        saveRepo(db.lots, "lots.dat");
        saveRepo(db.orders, "orders.dat");
        saveRepo(db.invoices, "invoices.dat");
    }

    
    static int loadAll(Database& db) {
        int loaded = 0;
        auto attempt = [&](const function<void()>& f) {
            try { f(); ++loaded; }
            catch (const FileError& e) { cout << "  [Load warning] " << e.what() << "\n"; }
        };
        attempt([&] { loadRepo(db.farmers, "farmers.dat"); });
        attempt([&] { loadRepo(db.buyers, "buyers.dat"); });
        attempt([&] { loadRepo(db.produce, "produce.dat"); });
        attempt([&] { loadRepo(db.lots, "lots.dat"); });
        attempt([&] { loadRepo(db.orders, "orders.dat"); });
        attempt([&] { loadRepo(db.invoices, "invoices.dat"); });
        db.rebuildQueue();
        return loaded;
    }

    
    static void checkFile(const string& path) {
        ifstream in(path, ios::binary);
        if (!in) throw FileError("File '" + path + "' does not exist or cannot be read.");
        in.seekg(0, ios::end);
        cout << "  File '" << path << "' opened OK (" << in.tellg() << " bytes).\n";
    }

    
    static bool selfTest() {
        filesystem::create_directories(DATA_DIR);
        Repository<Lot> lots;
        lots.add(Lot("T1", "P001", "F001", "2025-01-15", 250.5));
        lots.add(Lot("T2", "P002", "F002", "2025-02-01", MAX_LOT_QTY));      
        Repository<Order> orders;
        Order o("TO1", "B001", "2025-03-01");
        o += OrderItem("T1", "P001", 10.5, 40.0);
        o += OrderItem("T2", "P002", 3, 99.99);
        o += OrderItem("T3", "P003", 1, 5.0);                                
        orders.add(o);
        lots.get("T1").reserve(20); lots.get("T1").commitSale(5);

        saveRepo(lots, "selftest_lots.dat");
        saveRepo(orders, "selftest_orders.dat");
        Repository<Lot> lots2; Repository<Order> orders2;
        loadRepo(lots2, "selftest_lots.dat");
        loadRepo(orders2, "selftest_orders.dat");
        filesystem::remove(DATA_DIR + "selftest_lots.dat");
        filesystem::remove(DATA_DIR + "selftest_orders.dat");

        bool ok = lots2.size() == 2 && orders2.size() == 1;
        for (const Lot& a : lots.all()) {
            const Lot* b = lots2.findById(a.getId());
            ok = ok && b && b->getProduceId() == a.getProduceId() && b->getFarmerId() == a.getFarmerId() &&
                 b->getDate() == a.getDate() && b->getHarvested() == a.getHarvested() &&
                 b->getAvailable() == a.getAvailable() && b->getReserved() == a.getReserved() &&
                 b->getSold() == a.getSold();
        }
        const Order* o2 = orders2.findById("TO1");
        ok = ok && o2 && o2->itemCount() == 3 && o2->total() == o.total() && o2->getBuyerId() == "B001";
        return ok;
    }
};

#endif