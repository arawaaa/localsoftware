#include "logger.h"

#include "visit_stats.h"

#include <fstream>
#include <string>
#include <mutex>
#include <iomanip>
#include <thread>

// Constants
#ifndef ISLOCAL
const string INTERFACE = "wlp1s0";
#else
const string INTERFACE = "wlp0s20f3";
#endif
const string RX_FILE = "/sys/class/net/" + INTERFACE + "/statistics/rx_bytes";
const string TX_FILE = "/sys/class/net/" + INTERFACE + "/statistics/tx_bytes";
extern const string LOG_FILE = "/var/log/localsoftware/wlan_usage.log";

// Global speed state
double global_rx_speed = 0.0;
double global_tx_speed = 0.0;
mutex speed_mutex;

unsigned long long Logger::read_bytes(const string& filename) {
    ifstream f(filename);
    unsigned long long bytes = 0;
    if (f >> bytes) {
        return bytes;
    }
    return 0;
}

void Logger::log_entry(time_t ts, int d, int m, int y, int h, unsigned long long tx, unsigned long long rx) {
    ofstream f(LOG_FILE, ios::app);
    if (f) {
        f << "[" << ts << "] "
          << setw(2) << setfill('0') << d << "/"
          << setw(2) << setfill('0') << m << "/"
          << y << " " << h << " " << tx << " " << rx << "\n";
    }

    ofstream f2("/var/log/wlan_monitor/access.log", ios::out);
    VisitStats::getInstance().get_pretty_stats(f2);
}

void Logger::start() {
    unsigned long long rx_prev = read_bytes(RX_FILE);
    unsigned long long tx_prev = read_bytes(TX_FILE);

    chrono::zoned_time prev_time {chrono::current_zone(), chrono::system_clock::now()};
    chrono::year_month_day prev(chrono::floor<chrono::days>(prev_time.get_local_time()));
    chrono::hh_mm_ss prev_hms(prev_time.get_local_time() - chrono::floor<chrono::days>(prev_time.get_local_time()));

    unsigned long long hourly_rx = 0;
    unsigned long long hourly_tx = 0;
    unsigned long long daily_rx = 0;
    unsigned long long daily_tx = 0;

    while (true) {
        this_thread::sleep_for(chrono::seconds(1));

        unsigned long long rx_curr = read_bytes(RX_FILE);
        unsigned long long tx_curr = read_bytes(TX_FILE);

        unsigned long long rx_diff = (rx_curr >= rx_prev) ? (rx_curr - rx_prev) : 0;
        unsigned long long tx_diff = (tx_curr >= tx_prev) ? (tx_curr - tx_prev) : 0;

        // Update global speed guarded by mutex
        {
            lock_guard<mutex> lock(speed_mutex);
            global_rx_speed = static_cast<double>(rx_diff);
            global_tx_speed = static_cast<double>(tx_diff);
        }

        hourly_rx += rx_diff;
        hourly_tx += tx_diff;
        daily_rx += rx_diff;
        daily_tx += tx_diff;

        rx_prev = rx_curr;
        tx_prev = tx_curr;

        chrono::zoned_time now_time {chrono::current_zone(), chrono::system_clock::now()};
        chrono::year_month_day now(chrono::floor<chrono::days>(now_time.get_local_time()));
        chrono::hh_mm_ss now_hms(now_time.get_local_time() - chrono::floor<chrono::days>(now_time.get_local_time()));

        if (now_hms.hours() != prev_hms.hours()) {
            log_entry(now_time.get_local_time().time_since_epoch().count(),
                      static_cast<unsigned>(now.day()),
                      static_cast<unsigned>(now.month()),
                      static_cast<int>(now.year()),
                      now_hms.hours().count(),
                      hourly_tx,
                      hourly_rx);
            hourly_rx = 0;
            hourly_tx = 0;

            if (static_cast<unsigned>(prev.day()) != static_cast<unsigned>(now.day())) {
                log_entry(now_time.get_local_time().time_since_epoch().count(),
                      static_cast<unsigned>(now.day()),
                      static_cast<unsigned>(now.month()),
                      static_cast<int>(now.year()),
                      now_hms.hours().count(),
                      daily_tx,
                      daily_rx);
                daily_rx = 0;
                daily_tx = 0;
            }

            prev_time = now_time;
            prev = now;
            prev_hms = now_hms;
        }
    }
}
