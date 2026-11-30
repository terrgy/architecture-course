#include "totals_export.hpp"

#include "totals_csv.hpp"

#include <cerrno>
#include <cstdlib>
#include <fstream>
#include <stdexcept>
#include <system_error>

namespace pos::infrastructure::exporting {
    namespace {
        namespace fs = std::filesystem;

        void writeNewCsv(const fs::path& destination,
                         const application::total::ListTotalsForAllStudentsInRubricResult& report) {
            auto temporary = (destination.parent_path() / ".pos-export-XXXXXX").string();
            if (::mkdtemp(temporary.data()) == nullptr) {
                throw std::system_error(errno, std::generic_category(), "Cannot stage export for " + destination.string());
            }

            std::error_code cleanup_error;
            try {
                const auto staged_file = fs::path(temporary) / "totals.csv";
                std::ofstream output;
                output.exceptions(std::ios::failbit | std::ios::badbit);
                output.open(staged_file, std::ios::binary);
                try {
                    writeTotalsCsv(output, report);
                    output.close();
                } catch (const std::ios_base::failure& error) {
                    throw std::runtime_error("Cannot write export for " + destination.string() + ": " + error.what());
                }

                // Publish the completed report without replacing any existing path.
                fs::create_hard_link(staged_file, destination);
            } catch (...) {
                fs::remove_all(temporary, cleanup_error);
                throw;
            }
            fs::remove_all(temporary, cleanup_error);
        }
    }

    std::size_t TotalsExport::writeCsv(application::total::ListTotalsForAllStudentsInRubricRequest request,
                                      const std::filesystem::path& destination) {
        const auto report = m_list_totals.execute(request);
        writeNewCsv(destination, report);
        return report.totals.size();
    }
}
