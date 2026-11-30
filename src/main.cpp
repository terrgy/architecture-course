#include "bootstrap/configured_transaction_factory.hpp"
#include "console.hpp"

#include <boost/di.hpp>
#include <iostream>

int main(int argc, char** argv) {
    namespace cli = pos::infrastructure::cli;
    namespace di = boost::di;

    cli::StorageOptions storage_options;
    pos::bootstrap::ConfiguredTransactionFactory transactions{storage_options};
    const auto injector = di::make_injector(
        di::bind<pos::application::TransactionFactory>.to(transactions)
    );

    auto console = injector.create<cli::Console>();
    return console.run(argc, argv, storage_options, std::cout, std::cerr);
}
