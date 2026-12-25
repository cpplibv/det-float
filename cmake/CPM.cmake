# Downloads the pinned release of CPM.cmake and includes it.
# file(DOWNLOAD) skips the download when the file is there and matches the hash

set(cpm_version 0.43.2)
set(cpm_sha256 49a3bef91ceb65bb66d57255e12d1ffd22abc2f6408fa9fe4534c544a2f232aa)

if(CPM_SOURCE_CACHE)
    set(cpm_dir ${CPM_SOURCE_CACHE}/cpm)
elseif(DEFINED ENV{CPM_SOURCE_CACHE})
    set(cpm_dir $ENV{CPM_SOURCE_CACHE}/cpm)
else()
    set(cpm_dir ${CMAKE_BINARY_DIR}/cmake)
endif()
get_filename_component(cpm_file ${cpm_dir}/CPM_${cpm_version}.cmake ABSOLUTE)

file(DOWNLOAD
    https://github.com/cpm-cmake/CPM.cmake/releases/download/v${cpm_version}/CPM.cmake
    ${cpm_file}
    EXPECTED_HASH SHA256=${cpm_sha256}
)
include(${cpm_file})
