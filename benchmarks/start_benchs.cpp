#include "helpers.h"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

int main() {
    try {
        std::ifstream input("benchmarks/report.html");
        if (!input) {
            throw std::runtime_error("Cannot open benchmarks/report.html");
        }
        std::string report((std::istreambuf_iterator<char>(input)),
                           std::istreambuf_iterator<char>());
        constexpr std::string_view marker = "<!-- RESULTS -->";
        const auto position = report.find(marker);
        if (position == std::string::npos) {
            throw std::runtime_error("Report template is missing the results marker");
        }
        std::ostringstream rows;
        rows << std::fixed << std::setprecision(3);
        for (const auto &[operation, model, count, timing] : run_benchmarks()) {
            rows << "<tr data-operation=\"" << operation << "\" data-count=\"" << count
                 << "\"><th scope=\"row\">" << model << "</th><td>" << timing.median << "</td><td>"
                 << timing.minimum << "</td><td>" << timing.maximum
                 << "</td><td><meter min=\"0\"></meter></td></tr>\n";
        }
        report.replace(position, marker.size(), rows.str());
        std::cout << report;
        if (!std::cout.flush()) {
            throw std::runtime_error("Cannot write report");
        }
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
