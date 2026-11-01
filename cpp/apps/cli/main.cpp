// -----------------------------------------------------------------------------
// LSCMM backend command-line entry point.
// The Qt front end invokes this program with `LSCMM.exe -cf <configuration file>`.
// This entry point parses command-line arguments, reads the configured mode, and dispatches to the matching processor.
// -----------------------------------------------------------------------------
#include<memory>
#include<iostream>
#include<stdexcept>

#include "ProcessBase.hpp"
#include "single_point_positioning_processor.hpp"
#include "single_difference_processor.hpp"
#include "single_difference_multipath_processor.hpp"
#include "double_difference_processor.hpp"
#include "double_difference_multipath_processor.hpp"
#include "double_difference_multipath_position_processor.hpp"

#define PROGEAMNAME "Multipath"
#define VERSION "1.0" 

enum modeType {
    spp = 0, sdr = 1, sdrrem = 2, ddr = 3, ddrrem = 4, ddrrempos = 5, ecvf = 6, unknow = 7,
};

enum class ExitCode {
    Success = 0,
    InvalidConfiguration = 1,
    InputFailure = 2,
    SolveFailure = 4
};

modeType strToEnumMode(const std::string& S) {
    const std::string modes = mgut::lowerCase(S);
    modeType modeSet = modeType::unknow;
    if (modes == "spp") {
        modeSet = modeType::spp;
    }
    else if (modes == "sdr") {
        modeSet = modeType::sdr;
    }
    else if (modes == "sdrrem") {
        modeSet = modeType::sdrrem;
    }
    else if (modes == "ddr") {
        modeSet = modeType::ddr;
    }
    else if (modes == "ddrrem") {
        modeSet = modeType::ddrrem;
    }
    else if (modes == "ddrrempos") {
        modeSet = modeType::ddrrempos;
    }
    else if (modes == "ecvf") {
        modeSet = modeType::ecvf;
    }
    else {
        throw std::invalid_argument("Unsupported processing mode: " + modes);
    }
    return modeSet;
}

auto parseSimpleArgs(int argc, char* argv[]) {
    std::string programName = argv[0];
    std::string conffile;
    modeType modeEnum = modeType::unknow;

    for (int i = 1; i < argc; ++i) {
        std::string arg = mgut::lowerCase(argv[i]);

        if (arg == "-h" || arg == "--help") {
            std::cout << "usage: " << programName << " [option]\n";
            std::cout << "option:\n";
            std::cout << "  -h, --help     Display help information\n";
            std::cout << "  -v, --version  Display version information\n";
            std::cout << "  --capabilities  Print backend signal/ECVF capabilities as JSON\n";
            std::cout << "  -m <mode>      Processing mode\n";
            std::cout << "  -cf <conf>     Configuration file\n";
            exit(0);
        }
        else if (arg == "-v" || arg == "--version") {
            std::cout << VERSION << "\n";
            exit(0);
        }
        else if (arg == "-cf" && i + 1 < argc) {
            conffile = argv[++i];
            mgut::ConfReader cf(conffile);
            modeEnum = strToEnumMode(cf.getValue("mode"));
        }
        else {
            throw std::invalid_argument("Invalid parameter: " + arg);
        }
    }
    if (conffile.empty()) {
        throw std::invalid_argument("Missing required option: -cf <conf>");
    }
    return std::make_tuple(conffile, modeEnum);
}

int main(int argc, char* argv[]) {
    try {
        if (argc == 2 && std::string(argv[1]) == "--capabilities") {
            std::cout << ProcessBase::CapabilitiesJson() << std::endl;
            return static_cast<int>(ExitCode::Success);
        }
        cout << "LSCMM Startup successful " << std::endl;
        //Parse command-line arguments
        auto set = parseSimpleArgs(argc, argv);
        auto [conffile, modeEnum] = set;
        if (modeEnum == modeType::unknow) {
            std::cerr << "conf mode is invalid" << std::endl;
            return static_cast<int>(ExitCode::InvalidConfiguration);
        }

        // Dispatch processing.
        std::unique_ptr<ProcessBase> baseUniquePtr;
        switch (modeEnum) {
    case modeType::spp:
        baseUniquePtr = std::make_unique<SinglePointPositioningProcessor>();
        break;
    case modeType::sdr:
        baseUniquePtr = std::make_unique <SingleDifferenceProcessor>();
        break;
    case modeType::sdrrem:
        baseUniquePtr = std::make_unique <SingleDifferenceMultipathProcessor>();
        break;
    case modeType::ddr:
        baseUniquePtr = std::make_unique <DoubleDifferenceProcessor>();
        break;
    case modeType::ddrrem:
        baseUniquePtr = std::make_unique <DoubleDifferenceMultipathProcessor>();
        break;
    case modeType::ddrrempos:
        baseUniquePtr = std::make_unique <DoubleDifferenceMultipathPositionProcessor>();
        break;
    case modeType::ecvf:
        baseUniquePtr = std::make_unique<SinglePointPositioningProcessor>();
        break;
        default:
            return static_cast<int>(ExitCode::InvalidConfiguration);
        }

    //Opt Init
        baseUniquePtr->getConfset(conffile);

    //Calculate the empirical covariance function
        if (modeEnum == modeType::ecvf) {
            baseUniquePtr->outputEcvf();
            return static_cast<int>(ExitCode::Success);
        }

    //process
        //init pos (ave spp)
        if (modeEnum != modeType::spp) {
            const auto rovpos = baseUniquePtr->getRoverPoss();
            const auto refpos = baseUniquePtr->getRefPoss();
            if (refpos[0] == 0.0) {
                std::cerr << "Reference position is zero or unavailable." << std::endl;
                return static_cast<int>(ExitCode::InputFailure);
            }

            if (rovpos[0] == 0.0) {
                SinglePointPositioningProcessor rover_positioning_processor;
                rover_positioning_processor.getConfset(conffile);
                if (rover_positioning_processor.Solve() != 0) return static_cast<int>(ExitCode::SolveFailure);
                baseUniquePtr->setRoverPoss(rover_positioning_processor.GetAveragePosition());
            }
        }

        if (baseUniquePtr->Solve() != 0) return static_cast<int>(ExitCode::SolveFailure);
        return static_cast<int>(ExitCode::Success);
    }
    catch (const std::invalid_argument& e) {
        std::cerr << e.what() << std::endl;
        return static_cast<int>(ExitCode::InvalidConfiguration);
    }
    catch (const mgut::Exception& e) {
        std::cerr << e.what() << std::endl;
        return static_cast<int>(ExitCode::SolveFailure);
    }
    catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return static_cast<int>(ExitCode::SolveFailure);
    }
}
