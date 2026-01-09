#include <sdbus-c++/sdbus-c++.h>
#include <iostream>
#include <map>
#include <vector>
#include <thread>
#include <chrono>

using namespace std;

const string BLUEZ_SERVICE = "org.bluez";

struct Dev {
    string path_str;
    string mac;
    string name_val;
};

// get the objects from bluez
// returns a map of object paths
auto getAllObjects(sdbus::IConnection& conn) {
    map<sdbus::ObjectPath, map<string, map<string, sdbus::Variant>>> res;
    try {
        auto p = sdbus::createProxy(conn, BLUEZ_SERVICE, "/");
        // call the manager
        p->callMethod("GetManagedObjects")
           .onInterface("org.freedesktop.DBus.ObjectManager")
             .storeResultsTo(res);
    } catch (const sdbus::Error &err) {
        cerr << "err getting objs: " << err.getName() << " " << err.getMessage() << endl;
    }
    return res;
}

// helper to find adapter
string get_adapter(sdbus::IConnection& c) 
{
    auto objs = getAllObjects(c);
  for(auto & o : objs) {
        auto & ifaces = o.second;
        if(ifaces.find("org.bluez.Adapter1")!=ifaces.end()){
            return o.first;
        }
    }
  return "";
}

template<typename T> T getProp(sdbus::IConnection& bus, string path, string interfaceName, string propName) {
    try {
        auto proxy=sdbus::createProxy(bus, BLUEZ_SERVICE, path);
        sdbus::Variant v;
         proxy->callMethod("Get").onInterface("org.freedesktop.DBus.Properties")
          .withArguments(interfaceName, propName).storeResultsTo(v);
        return v.get<T>();
    }
    catch (const sdbus::Error &e)
    {
        cerr << "cant read prop " << propName << endl;
        return T{};
    }
}

void printAdapterInfo(sdbus::IConnection& c, string adpt) {
    cout << endl << "--- Adapter Info ---" << endl;
    string addr = getProp<string>(c, adpt, "org.bluez.Adapter1", "Address");
      bool on = getProp<bool>(c, adpt, "org.bluez.Adapter1", "Powered");

    cout << "Path: " << adpt << endl;
      cout << "MAC: " << addr << endl;
    cout << "Power: " << (on?"On":"Off") << endl;
}

vector<Dev> do_scan(sdbus::IConnection& conn, string adek) 
{
    cout << endl << "Scanning...." << endl;
    vector<Dev> d_list;

    try{
      auto p = sdbus::createProxy(conn, BLUEZ_SERVICE, adek);
        p->callMethod("StartDiscovery").onInterface("org.bluez.Adapter1");
      
      this_thread::sleep_for(chrono::seconds(5));

      p->callMethod("StopDiscovery").onInterface("org.bluez.Adapter1");

        auto mapvals = getAllObjects(conn);
        
        for(auto & item : mapvals)
        {
            auto & i = item.second;
            if(i.find("org.bluez.Device1") != i.end()) 
            {
                auto& properties = i["org.bluez.Device1"];
                string addr = "?";
                if(properties.count("Address")) addr = properties["Address"].get<string>();
                
                string n = "Unknown";
                  if(properties.count("Name")) n = properties["Name"].get<string>();

                d_list.push_back({item.first, addr, n});
            }
        }

        if(d_list.size() == 0) cout << "No devs found" << endl;
        else {
            int counter=0;
            for(auto & dd : d_list) {
                cout << counter++ << ". " << dd.mac << " (" << dd.name_val << ")" << endl;
            }
        }

    }catch(const sdbus::Error& e){
        cerr << "scan fail: " << e.getMessage() << endl;
    }
    return d_list;
}

void connect_pair_stuff(sdbus::IConnection& c, vector<Dev>& list) {
    if(list.empty()) return;

      cout << endl << "Pick index: ";
    int val;
    cin >> val;

    if(val < 0 || val >= list.size()) {
        cout << "Bad index" << endl; return;
    }

    auto & target = list[val];
      auto prox = sdbus::createProxy(c, BLUEZ_SERVICE, target.path_str);

    cout << endl << "Device Info:" << endl;
    bool p = getProp<bool>(c, target.path_str, "org.bluez.Device1", "Paired");
    bool conn = getProp<bool>(c, target.path_str, "org.bluez.Device1", "Connected");

    cout << "Name: " << target.name_val<<endl;
    cout<<"Paired: " << p << endl;
    cout << "Connected: " << conn << endl;

    if(!p) {
        // try pair
        try {
            prox->callMethod("Pair").onInterface("org.bluez.Device1");
            cout << "Paired ok" << endl;
        } catch(sdbus::Error& e) { cout << "pair err " << e.getMessage() << endl; }
    }

    if(!conn){
      try{
            prox->callMethod("Connect").onInterface("org.bluez.Device1");
            cout << "Connected ok" << endl;
      }catch(sdbus::Error&e){cout<<"conn err "<<e.getMessage()<<endl;}
    }
}

int main() {
    cout << "My Bluetooth App" << endl;

    auto connection = sdbus::createSystemBusConnection();
    string adpt_path = get_adapter(*connection);

    if(adpt_path == "") {
        cout << "no adapter" << endl;
        return 1;
    }

    bool pwr = getProp<bool>(*connection, adpt_path, "org.bluez.Adapter1", "Powered");
    if(!pwr) {
        cout << "adapter off" << endl;
        return 1;
    }

    printAdapterInfo(*connection, adpt_path);
    auto myDevs = do_scan(*connection, adpt_path);
    connect_pair_stuff(*connection, myDevs);

    return 0;
}
