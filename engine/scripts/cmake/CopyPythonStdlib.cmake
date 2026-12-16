if(NOT DEFINED SRC_LIB OR NOT DEFINED DST_LIB)
    message(FATAL_ERROR "CopyPythonStdlib: SRC_LIB and DST_LIB are required")
endif()

file(MAKE_DIRECTORY "${DST_LIB}")
file(COPY "${SRC_LIB}/" DESTINATION "${DST_LIB}"
    PATTERN "site-packages" EXCLUDE
    PATTERN "test" EXCLUDE
    PATTERN "venv" EXCLUDE
    PATTERN "__pycache__" EXCLUDE
    PATTERN "idlelib" EXCLUDE
    PATTERN "tkinter" EXCLUDE
    PATTERN "turtledemo" EXCLUDE
    PATTERN "ensurepip" EXCLUDE
    PATTERN "lib2to3" EXCLUDE
    PATTERN "pydoc_data" EXCLUDE
)
