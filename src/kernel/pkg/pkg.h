#ifndef MYDOS_PKG_H
#define MYDOS_PKG_H

#include <ff.h>

typedef enum pkg_install_result
{
    PKG_INSTALL_OK = 1,
    PKG_INSTALL_PARTIAL = 2,
    PKG_INSTALL_OPEN_FAILED = -1,
    PKG_INSTALL_TOO_LARGE = -2,
    PKG_INSTALL_READ_FAILED = -3,
    PKG_INSTALL_EMPTY = -4,
    PKG_INSTALL_INVALID_ARCHIVE = -5,
    PKG_INSTALL_MISSING_IMAGE = -6,
    PKG_INSTALL_DECOMPRESS_FAILED = -7,
    PKG_INSTALL_INVALID_IMAGE = -8,
    PKG_INSTALL_NO_FILES = -9,
    PKG_INSTALL_WRITE_FAILED = -10
} pkg_install_result_t;

int pkg_install_gpkg(const char *archive_path, char *executable_path,
                     unsigned int executable_capacity);
int mydos_zstd_decompress(const unsigned char *source, unsigned int source_size,
                          unsigned char *destination, unsigned int capacity,
                          unsigned int *destination_size);
int mydos_zstd_decompress_stream(FIL *source, unsigned int compressed_size,
                                 FIL *destination, unsigned int output_limit);

#endif
