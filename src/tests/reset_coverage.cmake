file(GLOB_RECURSE counters "${BUILD_DIR}/*.gcda")
if(counters)
    file(REMOVE ${counters})
endif()
