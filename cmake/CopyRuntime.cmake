if(runtime_files)
    file(MAKE_DIRECTORY "${destination}")
    file(COPY ${runtime_files} DESTINATION "${destination}")
endif()
