#include <iostream>
#include <service.hpp>
#include <string_view>

#include <fmt/base.h>
#include <fmt/format.h>

#include <boost/program_options.hpp>

namespace service {

void RunDeamon(int argc, char* argv[]) {
  namespace po = boost::program_options;
  // Declare the supported options.
  po::options_description desc("Allowed options");
  desc.add_options()("help", "produce help message")(
      "compression", po::value<int>(), "set compression level");

  po::variables_map vm;
  po::store(po::parse_command_line(argc, argv, desc), vm);
  po::notify(vm);

  if (vm.count("help")) {
    std::cout << desc;
    return;
  }

  std::ignore = argv;
  return;
}

}  // namespace service
