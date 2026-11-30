#ifndef SEQUENCES_H
#define SEQUENCES_H

/*
 * Sequence data structures
 */

#include <limits.h>
#include <stdbool.h>
#include <stdlib.h>

typedef enum
{
    SEQ_TYPE_UNSPECIFIED = 0,
    SEQ_TYPE_RNA,
    SEQ_TYPE_DNA,
    SEQ_TYPE_NUCLEIC, // RNA or DNA
    SEQ_TYPE_PROTEIN,
    SEQ_TYPE_INDETERMINATE, // Nucleic or protein
    SEQ_TYPE_UNKNOWN,       // ASCII with unregistered alphabet
    SEQ_TYPE_ERROR,
} SeqType;

typedef struct
{
    char *name;
    char *syms;
    char *gaps;
    unsigned int len;
    bool case_sensitive;
    int index_map[CHAR_MAX];
} Alphabet;

typedef struct
{
    char *header;
    char *seq;
    char *id;
    size_t len;
    SeqType type;
} SeqRecord;

typedef struct
{
    SeqRecord *data;
    size_t len;
} SeqRecordArray;

typedef struct
{
    size_t *indices;
    size_t len;
} UnalignedIndices;

typedef struct
{
    UnalignedIndices *data;
    size_t len;
} UnalignedIndicesArray;

extern Alphabet rna_alphabet;
extern Alphabet dna_alphabet;
extern Alphabet nucleic_alphabet;
extern Alphabet protein_alphabet;

extern Alphabet *base_alphabets[];
extern unsigned int n_base_alphabets;

int sequences_init_seq_record(SeqRecord *record, const char *header, const char *seq, const char *id);
void sequences_deinit_seq_record(SeqRecord *record);
SeqRecord *sequences_create_seq_record(const char *header, const char *seq, const char *id);
void sequences_destroy_seq_record(SeqRecord *record);

int sequences_init_seq_records(SeqRecordArray *records, size_t len);
void sequences_deinit_seq_records(SeqRecordArray *records);

int sequences_init_alphabet(Alphabet *alphabet,
                            const char *name, const char *syms, const char *gaps, bool case_sensitive);
void sequences_deinit_alphabet(Alphabet *alphabet);
int sequences_init_base_alphabets(void);
void sequences_deinit_base_alphabets(void);

int sequences_init_unaligned_indices(UnalignedIndices *unaligned_indices, size_t len);
void sequences_deinit_unaligned_indices(UnalignedIndices *unaligned_indices);
int sequences_init_unaligned_indices_array(UnalignedIndicesArray *indices_array, size_t len);
void sequences_deinit_unaligned_indices_array(UnalignedIndicesArray *indices_array);

int sequences_index_nongap_syms(Alphabet *alphabet, SeqRecord *record, UnalignedIndices *unaligned_indices);
int sequences_sym_in_alphabet(Alphabet *alphabet, char sym);
int sequences_sym_is_gap(Alphabet *alphabet, char sym);
int sequences_seq_in_alphabet(Alphabet *alphabet, const char *seq);
int sequences_seq_is_rna(const char *seq);
int sequences_seq_is_dna(const char *seq);
int sequences_seq_is_nucleic(const char *seq);
int sequences_seq_is_protein(const char *seq);

SeqType sequences_seq_to_seq_type(const char *seq);
Alphabet *sequences_seq_type_to_alphabet(SeqType type);

#endif // SEQUENCES_H
