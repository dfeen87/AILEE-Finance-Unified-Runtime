cmake_minimum_required(VERSION 3.15)
project(AILLE VERSION 26.0.0 LANGUAGES CXX)

# The public engine calls out-of-line advisory methods even when no advisory is
# bound. Export their implementations rather than an unusable header-only target.
add_library(aille STATIC
    aille_audit.cpp
    extensions/aille_btc.cpp
    extensions/aille_eth.cpp
    extensions/aille_oil.cpp
    extensions/aille_gold.cpp
    extensions/aille_silver.cpp
    extensions/aille_copper.cpp
    extensions/aille_natgas.cpp
    extensions/aille_platinum.cpp
    extensions/aille_forex_usd.cpp
    extensions/aille_volume_advisory.cpp
    extensions/aille_macro.cpp
    extensions/aille_stabilizer.cpp
    extensions/v7_execution_pipeline.cpp
    extensions/v7_2_pipeline.cpp
    extensions/v7_3_pipeline.cpp
    extensions/aille_spire.cpp
    extensions/aille_lantern.cpp
    extensions/aille_weathering.cpp
    extensions/aille_crown_walk.cpp
    extensions/aille_pilgrimage.cpp
    extensions/aille_arbitration.cpp
    extensions/aille_routing.cpp
    extensions/aille_governor_reconciliation.cpp
    extensions/aille_portfolio_constraints.cpp
    extensions/aille_temporal_consistency.cpp
    extensions/aille_stress_regime_override.cpp
    extensions/aille_meta_governance.cpp
    extensions/aille_membrane.cpp
    extensions/aille_anomaly.cpp
    extensions/aille_chart_intelligence.cpp
    extensions/aille_wnfs.cpp
    extensions/aille_unified_runtime.cpp
    extensions/aille_sync_adapter.cpp
)
add_library(AILLE::aille ALIAS aille)
target_compile_features(aille PUBLIC cxx_std_20)
target_include_directories(aille PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>
)
find_package(Threads REQUIRED)
target_link_libraries(aille PUBLIC Threads::Threads)

option(AILLE_BUILD_TESTS "Build the native trust-boundary regression suite" OFF)
if(AILLE_BUILD_TESTS)
    enable_testing()
    # No Python include path: exercise the actual standalone native SELL path.
    add_executable(trust_boundary_hardening tests/trust_boundary_hardening.cpp src/ailee_finance_governor.cpp)
    target_include_directories(trust_boundary_hardening PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(trust_boundary_hardening PRIVATE AILLE::aille)
    foreach(case engine_config engine_fallback engine_reconfigure sell_governor unified_evidence bound_governance concurrent_governance native_governance unified_replay durable_audit audit_snapshot canonical_math)
        add_test(NAME trust_${case} COMMAND trust_boundary_hardening ${case})
    endforeach()

    add_executable(plugin_registry_resilience tests/plugin_registry_resilience.cpp)
    target_link_libraries(plugin_registry_resilience PRIVATE AILLE::aille)
    add_test(NAME plugin_registry_resilience COMMAND plugin_registry_resilience)
    set_tests_properties(plugin_registry_resilience PROPERTIES TIMEOUT 5)

    add_executable(unified_server_request_validation tests/unified_server_request_validation.cpp)
    target_include_directories(unified_server_request_validation PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/external)
    target_link_libraries(unified_server_request_validation PRIVATE AILLE::aille)
    add_test(NAME unified_server_request_validation COMMAND unified_server_request_validation)

    # Clock compatibility is tested independently of the execution runtime.
    add_executable(sync_adapter_clock_tests tests/sync_adapter_clock.cpp extensions/aille_sync_adapter.cpp)
    target_compile_features(sync_adapter_clock_tests PRIVATE cxx_std_20)
    target_include_directories(sync_adapter_clock_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    foreach(case epoch cadence external rejection)
        add_test(NAME sync_clock_${case} COMMAND sync_adapter_clock_tests ${case})
    endforeach()
endif()

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
install(TARGETS aille EXPORT AILLETargets ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(FILES aille.hpp DESTINATION include)
# Preserve the existing installed header surface explicitly; new headers
# require API review instead of being exported by a directory wildcard.
set(AILLE_PUBLIC_EXTENSION_HEADERS
    extensions/aille_anomaly.hpp
    extensions/aille_arbitration.hpp
    extensions/aille_btc.hpp
    extensions/aille_chart_intelligence.hpp
    extensions/aille_copper.hpp
    extensions/aille_crown_walk.hpp
    extensions/aille_delta_v.hpp
    extensions/aille_enclave.hpp
    extensions/aille_eth.hpp
    extensions/aille_forex_usd.hpp
    extensions/aille_gold.hpp
    extensions/aille_governor_reconciliation.hpp
    extensions/aille_hal.hpp
    extensions/aille_ingest.hpp
    extensions/aille_lantern.hpp
    extensions/aille_macro.hpp
    extensions/aille_math.hpp
    extensions/aille_membrane.hpp
    extensions/aille_metrics.hpp
    extensions/aille_meta_governance.hpp
    extensions/aille_natgas.hpp
    extensions/aille_observability.hpp
    extensions/aille_oil.hpp
    extensions/aille_pilgrimage.hpp
    extensions/aille_platinum.hpp
    extensions/aille_portfolio_constraints.hpp
    extensions/aille_rest_api.hpp
    extensions/aille_routing.hpp
    extensions/aille_silver.hpp
    extensions/aille_spire.hpp
    extensions/aille_stabilizer.hpp
    extensions/aille_stress_regime_override.hpp
    extensions/aille_sync_adapter.hpp
    extensions/aille_temporal_consistency.hpp
    extensions/aille_unified_runtime.hpp
    extensions/aille_validation.hpp
    extensions/aille_volume_advisory.hpp
    extensions/aille_weathering.hpp
    extensions/aille_websocket.hpp
    extensions/aille_wnfs.hpp
    extensions/fibonacci.hpp
    extensions/v7_2_pipeline.hpp
    extensions/v7_3_pipeline.hpp
    extensions/v7_execution_pipeline.hpp
)
install(FILES ${AILLE_PUBLIC_EXTENSION_HEADERS} DESTINATION include/extensions)
# Preserve the relative include used by aille_volume_advisory.hpp.
install(FILES include/ailee_finance_governor.hpp DESTINATION include/include)
install(FILES
    ailee_plugins/IMarketDataSource.hpp
    ailee_plugins/IExecutionProvider.hpp
    ailee_plugins/IAnalyticsObserver.hpp
    ailee_plugins/ITradingAlertAdapter.hpp
    ailee_plugins/PluginRegistry.hpp
    DESTINATION include/ailee_plugins)
install(EXPORT AILLETargets NAMESPACE AILLE:: DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/AILLE)
configure_package_config_file(cmake/AILLEConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/AILLEConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/AILLE)
write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/AILLEConfigVersion.cmake
    VERSION ${PROJECT_VERSION} COMPATIBILITY SameMajorVersion)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/AILLEConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/AILLEConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/AILLE)
