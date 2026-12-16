set(DODOE_LUA_SOURCES
    "${CMAKE_CURRENT_LIST_DIR}/lua/lapi.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/lauxlib.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/lbaselib.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/lcode.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/lcorolib.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/lctype.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/ldblib.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/ldebug.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/ldo.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/ldump.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/lfunc.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/lgc.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/linit.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/liolib.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/llex.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/lmathlib.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/lmem.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/loadlib.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/lobject.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/lopcodes.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/loslib.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/lparser.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/lstate.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/lstring.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/lstrlib.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/ltable.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/ltablib.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/ltm.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/lundump.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/lutf8lib.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/lvm.c"
    "${CMAKE_CURRENT_LIST_DIR}/lua/lzio.c"
)

add_library(DodoeLua STATIC ${DODOE_LUA_SOURCES})
add_library(DodoeLua::Lua ALIAS DodoeLua)
target_include_directories(DodoeLua PUBLIC "${CMAKE_CURRENT_LIST_DIR}/lua")
set_target_properties(DodoeLua PROPERTIES
    C_STANDARD 99
    C_STANDARD_REQUIRED ON
    POSITION_INDEPENDENT_CODE ON
    FOLDER "ThirdParty/lua"
)

if(UNIX)
    target_link_libraries(DodoeLua PUBLIC m ${CMAKE_DL_LIBS})
endif()
