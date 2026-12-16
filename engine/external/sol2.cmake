add_library(sol2 INTERFACE)
add_library(sol2::sol2 ALIAS sol2)
target_include_directories(sol2 SYSTEM INTERFACE "${CMAKE_CURRENT_LIST_DIR}/sol2/include")
set_target_properties(sol2 PROPERTIES FOLDER "ThirdParty/sol2")
