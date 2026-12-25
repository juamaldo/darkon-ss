# Upstream Switch toolchain plus one Windows fix: devkitA64 writes C:/ paths into its depfiles,
# which MSYS2 make rejects ("multiple target patterns"), so let CMake scan headers itself.
include("${CMAKE_CURRENT_LIST_DIR}/yabause/src/nx/nx-toolchain.cmake")
set(CMAKE_DEPENDS_USE_COMPILER OFF)
