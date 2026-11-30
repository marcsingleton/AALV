#ifndef LINEFMT_H
#define LINEFMT_H

/*
 * Line-based sequence IO
 *
 * Each line contains a complete sequence, no headers
 */

#include <stdio.h>

#include "sequences.h"

int linefmt_fread(FILE *fp, SeqRecordArray *records);
int linefmt_read(const char *path, SeqRecordArray *records);
int linefmt_fwrite(FILE *fp, SeqRecordArray *records);
int linefmt_write(const char *path, SeqRecordArray *records);

#endif // LINEFMT_H
