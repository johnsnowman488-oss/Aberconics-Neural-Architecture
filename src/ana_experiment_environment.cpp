#include "ana_experiment.hpp"

#include <stdexcept>
#include <utility>

#ifndef ANA_SOURCE_REVISION
#define ANA_SOURCE_REVISION "unknown"
#endif
#ifndef ANA_BUILD_TYPE
#define ANA_BUILD_TYPE "unspecified"
#endif
#ifndef ANA_COMPILER_ID
#define ANA_COMPILER_ID "unknown"
#endif
#ifndef ANA_COMPILER_VERSION
#define ANA_COMPILER_VERSION "unknown"
#endif
#ifndef ANA_CMAKE_VERSION
#define ANA_CMAKE_VERSION "unknown"
#endif
#ifndef ANA_PLATFORM
#define ANA_PLATFORM "unknown"
#endif

namespace ana::experiment {
RunContext RunContext::capture(std::uint64_t run_seed, std::string config_hash,
                               std::string dataset_hash) {
    RunContext context;
    context.source_revision = ANA_SOURCE_REVISION;
    context.compiler_id = ANA_COMPILER_ID;
    context.compiler_version = ANA_COMPILER_VERSION;
    context.cmake_version = ANA_CMAKE_VERSION;
    context.build_type = ANA_BUILD_TYPE;
    context.platform = ANA_PLATFORM;
#if defined(_WIN32)
    context.platform = "windows";
#elif defined(__APPLE__)
    context.platform = "macos";
#elif defined(__linux__)
    context.platform = "linux";
#else
    context.platform = "unknown";
#endif
    context.config_fingerprint = std::move(config_hash);
    context.dataset_fingerprint = std::move(dataset_hash);
    context.seed = run_seed;
    if (context.source_revision.empty() || context.source_revision == "unknown")
        throw std::runtime_error("source revision unavailable; configure from a Git checkout or supply an explicit RunContext");
    if (context.config_fingerprint.empty() || context.dataset_fingerprint.empty())
        throw std::invalid_argument("config and dataset fingerprints must be supplied");
    return context;
}
} // namespace ana::experiment
