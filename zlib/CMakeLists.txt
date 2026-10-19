# Bundled zlib 1.3.2 (https://zlib.net), used on Windows only.
# Only the library sources are kept; see README for the upstream project.
PROJECT(ZLIB C)
SET(ZLIB_SRCS
adler32.c   compress.c  crc32.c     deflate.c
gzclose.c   gzlib.c     gzread.c    gzwrite.c
infback.c   inffast.c   inflate.c   inftrees.c
trees.c     uncompr.c   zutil.c
)
ADD_LIBRARY(zlib STATIC ${ZLIB_SRCS})
target_include_directories(zlib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
if(MSVC)
    target_compile_definitions(zlib PRIVATE _CRT_SECURE_NO_DEPRECATE _CRT_NONSTDC_NO_DEPRECATE)
endif()
