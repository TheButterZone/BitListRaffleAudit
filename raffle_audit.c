
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <inttypes.h>
#include <string.h>
#include <ctype.h>

#define SEED_COUNT (1ULL << 32)
#define MAX_LINE 4096
#define PROGRESS_INTERVAL (1ULL << 28)

typedef struct {
    char **names;
    size_t count;
} ParticipantList;

/*
 * Original JavaScript Mulberry32 algorithm.
 *
 * All arithmetic intentionally uses uint32_t
 * to reproduce JavaScript's 32-bit bitwise operations.
 */
static uint32_t mulberry32(uint32_t *state)
{
    uint32_t t = (*state += 0x6D2B79F5u);

    t = (t ^ (t >> 15)) * (t | 1u);
    t ^= t + ((t ^ (t >> 7)) * (t | 61u));

    return t ^ (t >> 14);
}

/*
 * Reproduces:
 *
 * Math.floor(rng() * (i + 1))
 *
 * using exact integer arithmetic.
 */
static uint32_t random_index(uint32_t *state, uint32_t range)
{
    uint32_t r = mulberry32(state);

    return (uint32_t)(
        ((uint64_t)r * range) >> 32
    );
}

/*
 * Load one participant per line.
 * Original ordering is preserved.
 */
static int load_participants(
    const char *filename,
    ParticipantList *list)
{
    FILE *file = fopen(filename, "r");

    if (!file) {
        perror("Cannot open participant file");
        return 0;
    }

    char line[MAX_LINE];

    list->names = NULL;
    list->count = 0;

    while (fgets(line, sizeof(line), file)) {
        size_t len = strlen(line);

        if (len == sizeof(line) - 1 &&
            line[len - 1] != '\n' &&
            !feof(file)) {
            fprintf(stderr, "Participant entry too long.\n");
            fclose(file);
            return 0;
        }

        while (len > 0 &&
               (line[len - 1] == '\n' ||
                line[len - 1] == '\r')) {
            line[--len] = '\0';
        }

        if (len == 0) {
            fprintf(stderr,
                    "Empty participant entry at line %zu.\n",
                    list->count + 1);
            fclose(file);
            return 0;
        }

        char *name = malloc(len + 1);

        if (!name) {
            perror("Memory allocation failed");
            fclose(file);
            return 0;
        }

        memcpy(name, line, len + 1);

        char **new_names = realloc(
            list->names,
            (list->count + 1) * sizeof(char *)
        );

        if (!new_names) {
            free(name);
            perror("Memory allocation failed");
            fclose(file);
            return 0;
        }

        list->names = new_names;
        list->names[list->count++] = name;
    }

    fclose(file);

    if (list->count < 2) {
        fprintf(stderr,
                "At least two participants are required.\n");
        return 0;
    }

    return 1;
}

static void free_participants(ParticipantList *list)
{
    for (size_t i = 0; i < list->count; i++)
        free(list->names[i]);

    free(list->names);
}

/*
 * Extract the final eight hexadecimal characters
 * of a 64-character Bitcoin block hash.
 */
static int hash_to_seed(const char *hash, uint32_t *seed)
{
    if (strlen(hash) != 64) {
        fprintf(stderr,
                "Block hash must contain exactly 64 hex characters.\n");
        return 0;
    }

    for (int i = 0; i < 64; i++) {
        if (!isxdigit((unsigned char)hash[i])) {
            fprintf(stderr, "Invalid block hash.\n");
            return 0;
        }
    }

    char suffix[9];

    memcpy(suffix, hash + 56, 8);
    suffix[8] = '\0';

    *seed = (uint32_t)strtoul(suffix, NULL, 16);

    return 1;
}

/*
 * Generate the original Fisher-Yates shuffle.
 */
static void shuffle(
    size_t *indices,
    size_t count,
    uint32_t seed)
{
    uint32_t state = seed;

    for (size_t i = 0; i < count; i++)
        indices[i] = i;

    for (size_t i = count - 1; i > 0; i--) {
        uint32_t j = random_index(
            &state,
            (uint32_t)(i + 1)
        );

        size_t temp = indices[i];
        indices[i] = indices[j];
        indices[j] = temp;
    }
}

/*
 * Reproduce one actual raffle result.
 */
static void verify_result(
    const ParticipantList *list,
    const char *hash)
{
    uint32_t seed;

    if (!hash_to_seed(hash, &seed))
        return;

    size_t *indices = malloc(
        list->count * sizeof(size_t)
    );

    if (!indices) {
        perror("Memory allocation failed");
        return;
    }

    shuffle(indices, list->count, seed);

    printf("\nBLOCK HASH: %s\n", hash);
    printf("32-BIT SEED: %08" PRIx32 "\n", seed);

    printf("\nFULL SHUFFLED RESULTS:\n");

    for (size_t i = 0; i < list->count; i++) {
        printf("%zu. %s\n",
               i + 1,
               list->names[indices[i]]);
    }

    free(indices);
}

/*
 * Exhaustively test all 2^32 possible seeds.
 */
static void analyze_distribution(
    const ParticipantList *list)
{
    size_t n = list->count;

    uint64_t *counts = calloc(n, sizeof(uint64_t));
    size_t *indices = malloc(n * sizeof(size_t));

    if (!counts || !indices) {
        perror("Memory allocation failed");
        free(counts);
        free(indices);
        return;
    }

    printf("\nPARTICIPANTS: %zu\n", n);
    printf("SEEDS: %" PRIu64 "\n", SEED_COUNT);
    printf("Testing every possible 32-bit seed...\n\n");

    fflush(stdout);

    for (uint64_t seed = 0; seed < SEED_COUNT; seed++) {

        shuffle(indices, n, (uint32_t)seed);

        counts[indices[0]]++;

        if (seed != 0 &&
            seed % PROGRESS_INTERVAL == 0) {

            fprintf(stderr,
                    "Progress: %.2f%%\n",
                    100.0 * (double)seed / SEED_COUNT);
        }
    }

    double expected = (double)SEED_COUNT / n;

    printf("\nEXHAUSTIVE DISTRIBUTION RESULTS\n\n");

    printf("%-6s %-24s %15s %12s %12s\n",
           "Place",
           "Participant",
           "Winning Seeds",
           "Probability",
           "Deviation");

    for (size_t i = 0; i < n; i++) {

        double probability =
            100.0 * (double)counts[i] / SEED_COUNT;

        double deviation =
            100.0 * ((double)counts[i] / expected - 1.0);

        printf("%-6zu %-24s %15" PRIu64
               " %11.6f%% %+11.6f%%\n",
               i + 1,
               list->names[i],
               counts[i],
               probability,
               deviation);
    }

    printf("\nExpected seeds per participant: %.2f\n",
           expected);

    printf("Total seeds examined: %" PRIu64 "\n",
           SEED_COUNT);

    free(counts);
    free(indices);
}

static void usage(const char *program)
{
    printf(
        "BitListRaffleAudit\n\n"
        "Usage:\n"
        "  %s --participants FILE --verify HASH\n"
        "  %s --participants FILE --analyze\n"
        "  %s --participants FILE --verify HASH --analyze\n\n"
        "Options:\n"
        "  --participants FILE   One participant per line\n"
        "  --verify HASH         Reproduce a raffle from a 64-char block hash\n"
        "  --analyze             Exhaustively test all 2^32 seeds\n"
        "  --help                Display this help\n",
        program, program, program
    );
}

int main(int argc, char *argv[])
{
    const char *filename = NULL;
    const char *hash = NULL;

    int verify = 0;
    int analyze = 0;

    for (int i = 1; i < argc; i++) {

        if (strcmp(argv[i], "--participants") == 0 &&
            i + 1 < argc) {
            filename = argv[++i];
        }
        else if (strcmp(argv[i], "--verify") == 0 &&
                 i + 1 < argc) {
            hash = argv[++i];
            verify = 1;
        }
        else if (strcmp(argv[i], "--analyze") == 0) {
            analyze = 1;
        }
        else if (strcmp(argv[i], "--help") == 0) {
            usage(argv[0]);
            return 0;
        }
        else {
            usage(argv[0]);
            return 1;
        }
    }

    if (!filename || (!verify && !analyze)) {
        usage(argv[0]);
        return 1;
    }

    ParticipantList list;

    if (!load_participants(filename, &list))
        return 1;

    printf("Loaded %zu participants from %s\n",
           list.count, filename);

    if (verify)
        verify_result(&list, hash);

    if (analyze)
        analyze_distribution(&list);

    free_participants(&list);

    return 0;
}
