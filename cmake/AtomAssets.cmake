# atom_copy_assets(<target> <folder>)
#
# Copies <folder> (for example a game's `assets/` folder) next to the
# executable of <target> on every build, keeping the folder name. Paths like
# "assets/hero.png" are resolved from the executable's folder at run time, so
# the game finds its files when run from the build folder or from an IDE.
function(atom_copy_assets target folder)
    get_filename_component(folder_name "${folder}" NAME)
    set(copy_target ${target}_copy_assets)
    add_custom_target(${copy_target}
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${folder}" "$<TARGET_FILE_DIR:${target}>/${folder_name}"
        COMMENT "Copying ${folder_name} for ${target}"
        VERBATIM
    )
    add_dependencies(${target} ${copy_target})
endfunction()
