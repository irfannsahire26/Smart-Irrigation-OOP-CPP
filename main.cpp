#include <iostream>
#include <vector>
#include <string>
#include <stdexcept>
#include <iomanip>
using namespace std;

class Crop {
protected:
    string cropName;
    double kcValue, minMoisture;
public:
    Crop(string n, double kc, double minM) {
        cropName = n; kcValue = kc; minMoisture = minM;
    }
    virtual ~Crop() {}
    virtual double dailyWaterUse(double et0) const { return kcValue * et0; }
    string getName() const { return cropName; }
    double getMinMoisture() const { return minMoisture; }
};

class Lettuce : public Crop { public: Lettuce() : Crop("Lettuce", 0.90, 40.0) {} };
class Cucumber : public Crop { public: Cucumber() : Crop("Cucumber", 1.15, 50.0) {} };

// Observer pattern
class alertNoty {
public:
    virtual ~alertNoty() {}
    virtual void receiveAlert(const string& alert) = 0;
};

class SoilMoistureSensor {
    double moistureLevel = 55.0;
    vector<alertNoty*> observers;
public:
    void addObserver(alertNoty* obs) { observers.push_back(obs); }
    double readMoisture() const { return moistureLevel; }
    void setMoisture(double val) {
        if (val < 0 || val > 100) throw invalid_argument("Moisture must be 0-100.");
        moistureLevel = val;
    }
    void notify(const string& alert) {
        for (int i = 0; i < observers.size(); i++) observers[i]->receiveAlert(alert);
    }
};

class Pump : public alertNoty {
    double powerKW = 0.75, totalMins = 0.0;
    int switchCount = 0;
public:
    void turnOn(double mins) {
        if (mins > 0) { switchCount++; totalMins += mins; }
    }
    void receiveAlert(const string& alert) override {
        cout << "  -> Pump alert: " << alert << endl;
    }
    int getSwitchCount() const { return switchCount; }
    double getKWh() const { return powerKW * (totalMins / 60.0); }
    void reset() { switchCount = 0; totalMins = 0.0; }
};

class AlertLogger : public alertNoty {
    vector<string> logs;
public:
    void receiveAlert(const string& alert) override { logs.push_back(alert); }
    void displayLogs() const { cout << "Alerts logged: " << logs.size() << endl; }
    void clear() { logs.clear(); }
};

// Strategy pattern
class IrrigationStrategy {
public:
    virtual ~IrrigationStrategy() {}
    virtual double durationWateringTime(const Crop& c, double m, double rain) const = 0;
    virtual string getName() const = 0;
};

class TimerStrategy : public IrrigationStrategy {
public:
    double durationWateringTime(const Crop& c, double m, double rain) const override {
        return 15.0;
    }
    string getName() const override { return "TimerStrategy"; }
};

class RainStrategy : public IrrigationStrategy {
public:
    double durationWateringTime(const Crop& c, double m, double rain) const override {
        if (rain > 5.0) return 0.0;
        if (m < c.getMinMoisture()) return 20.0;
        return 10.0;
    }
    string getName() const override { return "RainStrategy"; }
};

class IrrigationController {
    Crop* crop;
    SoilMoistureSensor* sensor;
    Pump* pump;
    AlertLogger* logger;
    IrrigationStrategy* strategy;
    double tariffRate;
public:
    IrrigationController(Crop* c, SoilMoistureSensor* s, Pump* p, AlertLogger* l, double rate) {
        if (rate <= 0) throw invalid_argument("Tariff must be > 0.");
        crop = c; sensor = s; pump = p; logger = l; strategy = nullptr; tariffRate = rate;
    }
    void setStrategy(IrrigationStrategy* s) { strategy = s; }

    void runSimulation(int days) {
        pump->reset(); logger->clear(); sensor->setMoisture(55.0);
        double rainData[6] = {0, 0, 8, 0, 0, 6};

        cout << "\n--- " << crop->getName() << " | " << strategy->getName() << " (" << days << " days) ---" << endl;
        for (int day = 1; day <= days; day++) {
            double rain = rainData[(day - 1) % 6];
            double m = sensor->readMoisture() - crop->dailyWaterUse(4.5) + (rain * 1.5);
            if (m < 0) m = 0;
            if (m > 100) m = 100;
            sensor->setMoisture(m);

            if (m < crop->getMinMoisture())
                sensor->notify("Day " + to_string(day) + " low moisture (" + to_string((int)m) + "%)");

            double mins = strategy->durationWateringTime(*crop, m, rain);
            pump->turnOn(mins);
            double newM = m + mins * 0.8;
            sensor->setMoisture(newM > 100 ? 100 : newM);
        }

        double kwh = pump->getKWh();
        cout << fixed << setprecision(2);
        cout << "Pump ON: " << pump->getSwitchCount() << " times" << endl;
        cout << "Energy: " << kwh << " kWh" << endl;
        cout << "Cost: RM " << kwh * tariffRate << endl;
        logger->displayLogs();
    }
};

int main() {
    try {
        int choice; double rate;
        cout << "Crop (1=Lettuce, 2=Cucumber): "; cin >> choice;
        cout << "Tariff (RM/kWh): "; cin >> rate;

        Lettuce l; Cucumber c;
        Crop* crop = nullptr;
        if (choice == 1) crop = &l;
        else if (choice == 2) crop = &c;
        else throw invalid_argument("Invalid crop.");

        SoilMoistureSensor sensor; Pump pump; AlertLogger logger;
        sensor.addObserver(&pump);
        sensor.addObserver(&logger);

        IrrigationController ctrl(crop, &sensor, &pump, &logger, rate);
        TimerStrategy timer; RainStrategy rain;

        ctrl.setStrategy(&timer); ctrl.runSimulation(30);
        ctrl.setStrategy(&rain);  ctrl.runSimulation(30);
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << endl;
    }
    return 0;
}