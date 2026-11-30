#include <ctype.h>
#include <string.h>

#include "sequences.h"

Alphabet rna_alphabet = {
    .name = "rna",
    .syms = "ACGUN.-",
    .gaps = ".-",
    .case_sensitive = false,
};
Alphabet dna_alphabet = {
    .name = "dna",
    .syms = "ACGTN.-",
    .gaps = ".-",
    .case_sensitive = false,
};
Alphabet nucleic_alphabet = {
    .name = "nucleic",
    .syms = "ACGTUN.-",
    .gaps = ".-",
    .case_sensitive = false,
};
Alphabet protein_alphabet = {
    .name = "protein",
    .syms = "ACDEFGHIKLMNPQRSTVWYX.-",
    .gaps = ".-",
    .case_sensitive = false,
};

Alphabet *base_alphabets[] = {
    &rna_alphabet,
    &dna_alphabet,
    &nucleic_alphabet,
    &protein_alphabet,
};
unsigned int n_base_alphabets = sizeof(base_alphabets) / sizeof(Alphabet *);

int sequences_init_seq_record(SeqRecord *record, const char *header, const char *seq, const char *id)
{
    if (!record || !header || !seq || !id)
        return -1;
    char *new_header = strdup(header);
    char *new_seq = strdup(seq);
    char *new_id = strdup(id);
    if (!new_header || !new_seq || !new_id)
    {
        free(new_header);
        free(new_seq);
        free(new_id);
        return -1;
    }
    record->header = new_header;
    record->seq = new_seq;
    record->id = new_id;
    record->type = SEQ_TYPE_UNSPECIFIED;
    return 0;
}

void sequences_deinit_seq_record(SeqRecord *record)
{
    if (!record)
        return;
    free(record->header);
    free(record->seq);
    free(record->id);
    record->type = SEQ_TYPE_UNSPECIFIED;
}

SeqRecord *sequences_create_seq_record(const char *header, const char *seq, const char *id)
{
    SeqRecord *record = malloc(sizeof(SeqRecord));
    if (!record)
        return NULL;
    int retcode = sequences_init_seq_record(record, header, seq, id);
    if (retcode != 0)
    {
        free(record);
        return NULL;
    }
    return record;
}

void sequences_destroy_seq_record(SeqRecord *record)
{
    sequences_deinit_seq_record(record);
    free(record);
}

int sequences_init_seq_records(SeqRecordArray *records, size_t len)
{
    if (!records)
        return -1;
    SeqRecord *data = calloc(len, sizeof(SeqRecord));
    if (!data)
        return -1;
    records->data = data;
    records->len = len;
    return 0;
}

void sequences_deinit_seq_records(SeqRecordArray *records)
{
    if (!records)
        return;
    for (size_t i = 0; i < records->len; i++)
        sequences_deinit_seq_record(records->data + i);
    free(records->data);
    records->len = 0;
}

int sequences_init_alphabet(Alphabet *alphabet,
                            const char *name, const char *syms, const char *gaps, bool case_sensitive)
{
    if (!alphabet || !name || !syms || !gaps)
        return -1;
    Alphabet test_alphabet;
    char *new_name = strdup(name);
    char *new_syms = strdup(syms);
    char *new_gaps = strdup(gaps);
    if (!new_name || !new_syms || !new_gaps)
        goto error;

    // Check syms
    for (unsigned int i = 0; i < CHAR_MAX; i++)
        test_alphabet.index_map[i] = -1;
    unsigned short len = 0;
    for (const char *sym = syms; *sym != '\0'; sym++)
    {
        if (!isascii(*sym))
            goto error;
        if (!case_sensitive && isalpha(*sym))
        {
            unsigned int index0, index1;
            if (isupper(*sym))
            {
                index0 = *sym;
                index1 = tolower(*sym);
            }
            else
            {
                index0 = toupper(*sym);
                index1 = *sym;
            }
            if (test_alphabet.index_map[index0] != -1)
                continue;
            test_alphabet.index_map[index0] = len;
            test_alphabet.index_map[index1] = len;
            len++;
        }
        else
        {
            unsigned int index = *sym;
            if (test_alphabet.index_map[index] != -1)
                continue;
            test_alphabet.index_map[index] = len;
            len++;
        }
    }

    // Check gaps
    for (const char *sym = gaps; *sym != '\0'; sym++)
        if (sequences_sym_in_alphabet(&test_alphabet, *sym) < 1)
            goto error;

    alphabet->name = new_name;
    alphabet->syms = new_syms;
    alphabet->gaps = new_gaps;
    alphabet->len = len;
    alphabet->case_sensitive = case_sensitive;
    memcpy(alphabet->index_map, test_alphabet.index_map, sizeof(test_alphabet.index_map));
    return 0;

error:
    free(new_name);
    free(new_syms);
    free(new_gaps);
    return -1;
}

void sequences_deinit_alphabet(Alphabet *alphabet)
{
    if (!alphabet)
        return;
    for (unsigned int i = 0; i < CHAR_MAX; i++)
        alphabet->index_map[i] = -1;
    free(alphabet->name);
    free(alphabet->syms);
    free(alphabet->gaps);
    alphabet->name = NULL;
    alphabet->syms = NULL;
    alphabet->gaps = NULL;
}

int sequences_init_base_alphabets(void)
{
    int retcode = 0;
    for (unsigned int i = 0; i < n_base_alphabets; i++)
    {
        Alphabet *alphabet = base_alphabets[i];
        retcode = sequences_init_alphabet(alphabet, alphabet->name,
                                          alphabet->syms, alphabet->gaps,
                                          alphabet->case_sensitive);
        if (retcode != 0)
            return retcode;
    }
    return retcode;
}

void sequences_deinit_base_alphabets(void)
{
    for (unsigned int i = 0; i < n_base_alphabets; i++)
    {
        Alphabet *alphabet = base_alphabets[i];
        sequences_deinit_alphabet(alphabet);
    }
}

int sequences_init_unaligned_indices(UnalignedIndices *unaligned_indices, size_t len)
{
    if (!unaligned_indices || len == 0)
        return -1;
    size_t *indices = malloc(len * sizeof(size_t));
    if (!indices)
        return -1;
    unaligned_indices->indices = indices;
    unaligned_indices->len = len;
    return 0;
}

void sequences_deinit_unaligned_indices(UnalignedIndices *unaligned_indices)
{
    if (!unaligned_indices)
        return;
    free(unaligned_indices->indices);
    unaligned_indices->len = 0;
}

int sequences_init_unaligned_indices_array(UnalignedIndicesArray *indices_array, size_t len)
{
    if (!indices_array || len == 0)
        return -1;
    UnalignedIndices *data = calloc(len, sizeof(UnalignedIndices));
    if (!data)
        return -1;
    indices_array->data = data;
    indices_array->len = len;
    return 0;
}

void sequences_deinit_unaligned_indices_array(UnalignedIndicesArray *indices_array)
{
    if (!indices_array)
        return;
    for (size_t i = 0; i < indices_array->len; i++)
        sequences_deinit_unaligned_indices(indices_array->data + i);
    free(indices_array->data);
    indices_array->len = 0;
}

int sequences_index_nongap_syms(Alphabet *alphabet, SeqRecord *record, UnalignedIndices *unaligned_indices)
{
    if (!alphabet || !record || !unaligned_indices)
        return -1;
    int retcode = sequences_init_unaligned_indices(unaligned_indices, record->len);
    if (retcode != 0)
        return -1;
    size_t index = 0;
    for (size_t i = 0; i < record->len; i++)
    {
        unaligned_indices->indices[i] = index;

        char sym = record->seq[i];
        int is_gap = sequences_sym_is_gap(alphabet, sym);
        if (!is_gap)
            index++;
    }
    return 0;
}

int sequences_sym_in_alphabet(Alphabet *alphabet, char sym)
{
    if (!alphabet)
        return -1;
    if (!isascii(sym))
        return -1;
    unsigned int index = sym;
    if (alphabet->index_map[index] == -1)
        return 0;
    return 1;
}

int sequences_sym_is_gap(Alphabet *alphabet, char sym)
{
    if (!alphabet)
        return -1;
    int retcode = sequences_sym_in_alphabet(alphabet, sym);
    if (retcode < 1)
        return retcode;
    for (char *gap_sym = alphabet->gaps; *gap_sym != 0; gap_sym++)
        if (*gap_sym == sym)
            return 1;
    return 0;
}

int sequences_seq_in_alphabet(Alphabet *alphabet, const char *seq)
{
    if (!alphabet || !seq)
        return -1;
    for (const char *sym = seq; *sym != '\0'; sym++)
    {
        int retcode = sequences_sym_in_alphabet(alphabet, *sym);
        if (retcode < 1)
            return retcode;
    }
    return 1;
}

int sequences_seq_is_rna(const char *seq)
{
    return sequences_seq_in_alphabet(&rna_alphabet, seq);
}

int sequences_seq_is_dna(const char *seq)
{
    return sequences_seq_in_alphabet(&dna_alphabet, seq);
}

int sequences_seq_is_nucleic(const char *seq)
{
    return sequences_seq_in_alphabet(&nucleic_alphabet, seq);
}

int sequences_seq_is_protein(const char *seq)
{
    return sequences_seq_in_alphabet(&protein_alphabet, seq);
}

SeqType sequences_seq_to_seq_type(const char *seq)
{
    int is_rna = sequences_seq_is_rna(seq);
    int is_dna = sequences_seq_is_dna(seq);
    int is_nucleic = sequences_seq_is_nucleic(seq);
    int is_protein = sequences_seq_is_protein(seq);

    if (is_rna == -1 || is_dna == -1 || is_nucleic == -1 || is_protein == -1)
        return SEQ_TYPE_ERROR;

    if ((is_nucleic == 1) && (is_protein == 1))
        return SEQ_TYPE_INDETERMINATE;
    else if (is_nucleic == 1)
    {
        if (is_rna == 1 && is_dna == 0)
            return SEQ_TYPE_RNA;
        else if (is_rna == 0 && is_dna == 1)
            return SEQ_TYPE_DNA;
        else if (is_rna == 1 && is_dna == 1) // No T or U
            return SEQ_TYPE_NUCLEIC;
        else // T and U
            return SEQ_TYPE_NUCLEIC;
    }
    else if (is_protein == 1)
        return SEQ_TYPE_PROTEIN;
    else
        return SEQ_TYPE_UNKNOWN;
}

Alphabet *sequences_seq_type_to_alphabet(SeqType type)
{
    Alphabet *alphabet;
    switch (type)
    {
    case SEQ_TYPE_RNA:
        alphabet = &rna_alphabet;
        break;
    case SEQ_TYPE_DNA:
        alphabet = &dna_alphabet;
        break;
    case SEQ_TYPE_NUCLEIC:
        alphabet = &nucleic_alphabet;
        break;
    case SEQ_TYPE_PROTEIN:
        alphabet = &protein_alphabet;
        break;
    default:
        alphabet = NULL;
    }
    return alphabet;
}
