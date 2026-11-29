add_library(neurogenic_protocol_fixture src/protocol_fixture.cpp)
target_include_directories(neurogenic_protocol_fixture PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include
  ${CMAKE_CURRENT_SOURCE_DIR}/upstream)
target_compile_features(neurogenic_protocol_fixture PUBLIC cxx_std_20)
add_library(neurogenic_production_protocol src/production_protocol.cpp)
target_include_directories(neurogenic_production_protocol PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include
  ${CMAKE_CURRENT_SOURCE_DIR}/upstream
  ${CMAKE_SOURCE_DIR}/firmware/generated)
target_link_libraries(neurogenic_production_protocol PUBLIC neurogenic_core)
target_compile_features(neurogenic_production_protocol PUBLIC cxx_std_20)
