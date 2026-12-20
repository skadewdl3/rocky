/**
 * @file cli.h
 * @brief Parse command-line options for the Rocky compiler.
 * @ingroup Core
 */

#ifndef ROCKY_CLI_H
#define ROCKY_CLI_H

#include <stddef.h>
#include <stdio.h>

/** Opaque state used to collect and parse compiler options. */
typedef struct RockyCliParser RockyCliParser;
struct argparse_option;

/** Values read from command-line arguments. */
typedef struct {
    const char* input_file;       /**< First source file, or NULL. */
    const char* inline_code;      /**< Source text passed with -c, or NULL. */
    int input_file_count;         /**< Number of positional source files. */
    int inline_code_count;        /**< Number of inline source options. */
    int dump_tokens;              /**< Non-zero when token output is requested. */
    int dump_ast;                 /**< Non-zero when AST output is requested. */
    int dump_symbol_table;        /**< Non-zero when symbol output is requested. */
} RockyCliOptions;

/** Result of parsing command-line arguments. */
typedef enum {
    ROCKY_CLI_PARSE_OK = 0,    /**< Options were parsed. */
    ROCKY_CLI_PARSE_HELP = 1,  /**< Help was requested and printed. */
    ROCKY_CLI_PARSE_ERROR = 2, /**< Parsing or setup failed. */
} RockyCliParseStatus;

/** @brief Resets all option values to their default state. */
void rocky_cli_options_init(RockyCliOptions* options);

/**
 * @brief Creates a parser and registers built-in options.
 * @param options Option storage that receives parsed values.
 * @return Parser state, or NULL if setup fails.
 *
 * The parser does not own @p options. Keep it alive until the parser is freed.
 */
RockyCliParser* rocky_cli_parse_init(RockyCliOptions* options);

/** @brief Frees parser state; it does not free the option storage. */
void rocky_cli_parser_free(RockyCliParser* parser);

/**
 * @brief Adds one option definition to the parser.
 * @return Non-zero on success, or zero for invalid input or allocation failure.
 *
 * The parser copies the option definition. Pointers inside that definition
 * must remain valid while parsing.
 */
int rocky_cli_parser_add_option(RockyCliParser* parser, const struct argparse_option* option);

/**
 * @brief Reads command-line arguments into the supplied option storage.
 * @param parser Parser created by @ref rocky_cli_parse_init.
 * @param argc Argument count.
 * @param argv Argument strings.
 * @param errbuf Optional output buffer for setup errors.
 * @param errbuf_size Size of @p errbuf in bytes.
 * @return Parse status, including whether the user requested help.
 */
RockyCliParseStatus rocky_cli_parse(RockyCliParser* parser, int argc, char** argv, char* errbuf,
                                    size_t errbuf_size);

/** @brief Prints compiler usage text to a stream. */
void rocky_cli_print_usage(FILE* out, const char* program_name);

#endif
