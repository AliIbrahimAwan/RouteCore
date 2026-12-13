# Builds the core library always, and the GUI only if BUILD_GUI is ON.
add_subdirectory(core)

if(BUILD_GUI)
    add_subdirectory(gui)
endif()
