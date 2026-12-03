#include "ana_experiment.hpp"

#include <stdexcept>
#include <utility>

#ifndef ANA_SOURCE_REVISION
#define ANA_SOURCE_REVISION "unknown"
#endif
#ifndef ANA_BUILD_TYPE
#define ANA_BUILD_TYPE "unspecified"
#endif

namespace ana::experiment {
RunContext RunContext::capture(std::uint64_t run_seed,
                               std::string config_hash,
                               std::string dataset_hash) {
    RunContext context;
    context.source_revision = ANA_SOURCE_REVISION;
    context.compiler_id = __VERSION__;
#if defined(__clang__)
    context.compiler_id = "Clang";
#elif defined(__GNUC__)
    context.compiler_id = "GNU";
#elif defined(_MSC_VER)
    context.compiler_id = "MSVC";
#endif
    context.compiler_version = __VERSION__;
    context.build_type = ANA_BUILD_TYPE;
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
        throw std::runtime_error("source revision unavailable; configure from a Git checkout or supply explicit RunContext");
    return context;
}
} // namespace ana::experiment
