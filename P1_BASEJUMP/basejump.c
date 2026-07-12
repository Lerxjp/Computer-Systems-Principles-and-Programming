#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <ctype.h>
// #include <Required library.h>
#include <tinyexpr.h>

/* Storage for base arguments */
typedef struct {
    int inbase;
    char* obases;
    char* inFile;
} Based;

// --inbase and --obases maximum and minimum base size
#define BASE_MIN 2
#define BASE_MAX 36

/* base_ten()
 * __________
 * Checks if the provided base is in base 10, i.e. 2.
 *
 * arg: Argument containing the provided input base.
 *
 * Returns: True if number is base 10, false otherwise.
 */
bool base_ten(char* arg)
{
    if (arg == NULL || *arg == '\0') {
        return false;
    }
    if (arg[0] == '+' || arg[0] == '-') {
        return false;
    }
    char* end;
    long int num = strtol(arg, &end, 10);
    if (num != '\0' && end != arg && *end == '\0') {
        return true;
    }

    return false;
}

/* string_base_ten()
 * _________________
 *
 * arg: Argument containing the provided output bases.
 *
 * Returns: True if each number in the obase string is of base ten, false
 *      otherwise.
 */
bool string_base_ten(char* arg)
{
    if (arg[0] == ',' || arg[strlen(arg) - 1] == ',') {
        return false;
    }

    char* dupe = strdup(arg);
    char* token = strtok(dupe, ",");
    int seen_base[37] = {0};

    while (token != NULL) {
        if (!base_ten(token)) {
            free(dupe);
            return false;
        }
        if (atoi(token) < BASE_MIN || atoi(token) > BASE_MAX) {
            free(dupe);
            return false;
        }
        if (seen_base[atoi(token)]) {
            free(dupe);
            return false;
        }
        seen_base[atoi(token)] = 1;
        token = strtok(NULL, ",");
    }
    free(dupe);
    return true;
}

/* verify_args()
 * _____________
 * Verifies whether the provided commandline arguments are valid.
 *
 * argc: Number of arguments provided by a user.
 * argv[]: Array of arguments provided by a user.
 *
 * Returns: True if provided argument is valid, false otherwise.
 *
 */
bool verify_args(int argc, char* argv[])
{
    if (argc > 7) {
        return false;
    }
    int inbaseFlag = 0;
    int obaseFlag = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--inbase") == 0) {
            inbaseFlag++;
            if (i == (argc - 1)) {
                return false;
            } else if (!base_ten(argv[i + 1]) || atoi(argv[i + 1]) < BASE_MIN
                    || atoi(argv[i + 1]) > BASE_MAX || inbaseFlag > 1) {
                return false;
            }
            i++;
        } else if (strcmp(argv[i], "--obases") == 0) {
            if (i == (argc - 1)) {
                return false;
            } else if (!string_base_ten(argv[i + 1]) || obaseFlag > 1) {
                return false;
            }
            i++;
        } else if (strcmp(argv[i], "--file") == 0) {
            if (i == argc - 1) {
                return false;
            }
            i++;
        } else {
            return false;
        }
    }
    return true;
}

/* save_args()
 * ___________
 * Initializes the supplied arguments by saving them in the Based struct.
 *
 * argc: Number of command line arguments supplied by a user.
 * argv[]: Character array of arguments provided by a user.
 * args: Typedef struct passed in order to save provided arguments.
 *
 * Returns: Nothing.
 */
void save_args(int argc, char* argv[], Based* args)
{
    args->obases = args->inFile = NULL;
    args->inbase = 0;

    for (int i = 1; i < argc; i++) {

        if (strcmp(argv[i], "--inbase") == 0) {
            args->inbase = atoi(argv[i + 1]);
        }

        if (strcmp(argv[i], "--obases") == 0) {
            args->obases = argv[i + 1];
        }

        if (strcmp(argv[i], "--file") == 0 && i + 1 < argc) {
            args->inFile = argv[i + 1];
        }
    }
}

/* print_obases()
 * ______________
 * Prints out the provided obases once the program has started. Specifically if
 *      a file was provided.
 *
 * obases: string of Obases provided by a user, and aquired from the Based
 *      struct.
 *
 * Returns: nothing.
 */
void print_obases(char* obases)
{
    char* dupe = strdup(obases);
    char* token = strtok(dupe, ",");

    printf("The output bases are: ");
    int first = 1;
    while (token) {
        if (!first) {
            printf(", ");
        }
        printf("%s", token);
        first = 0;
        token = strtok(NULL, ",");
    }
    printf("\n");
    free(dupe);
}

/* check_inFile_open()
 * ___________________
 * Checks if the provided file can be opened or not.
 *
 * inFile: File name provided by a user.
 *
 * Errors: Prints ,basejump: unable to read from input file "filename ", where
 *      filename is the name of the file. Exits with status 4
 *
 * Returns: Nothing.
 */
void check_inFile_open(char* inFile)
{
    FILE* fp = fopen(inFile, "r");
    if (!fp) {
        fprintf(stderr, "basejump: unable to read from input file \"%s\"\n",
                inFile);
        exit(4);
    }
    fclose(fp);
}

/* handle_obase_outputs()
 * ______________________
 * Prints a converted result (either provided input or an evaluated expression)
 *      in specified base to stdout.
 *
 * obases: String of obases provided by user, or aquired from Based struct.
 * result: provided number in base 10 or evaluated expression.
 *
 * Returns: Nothing.
 */
void handle_obase_outputs(const char* obases, unsigned long long result)
{
    char* dupe = strdup(obases);
    char* token = strtok(dupe, ",");
    while (token != NULL) {
        fprintf(stdout, "Base %s: %s\n", token,
                convert_int_to_str_any_base(result, atoi(token)));
        token = strtok(NULL, ",");
    }
    free(dupe);
}

/* check_valid_for_inbase()
 * ________________________
 * Validates whether or not a provided character is valid for the provided base.
 *
 * c: Character to validate against base.
 * base: Base to validate the provided character.
 *
 * Returns: True if character is valid for base, false otherwise.
 */
bool check_valid_for_inbase(char c, int base)
{
    char upperCase = toupper(c);
    if (isdigit(upperCase)) {
        if ((upperCase - '0') < base) {
            return true;
        }
    } else if (isalpha(c)) {
        if ((upperCase - 'A' + 10) < base) {
            return true;
        }
    }
    return false;
}

/* evaluate_with_file()
 * ____________________
 * Display and evaluation if a file was provided.
 *
 * args: Structure that stores the provided inbase, obases, and inputfile.
 *
 * Errors: Prints, Expression "expression " cannot be evaluated. Where
 * expression is replaced by the raw line from the inputfile, to standard error.
 *
 * Returns: Nothing.
 */
void evaluate_with_file(Based* args)
{
    FILE* fp = fopen(args->inFile, "r");
    char line[1024];
    while ((fgets(line, sizeof(line), fp)) != NULL) {
        char* str = strchr(line, ' ');
        char* ptr = strchr(line, '\n');
        if (ptr != NULL) {
            *ptr = '\0';
        }
        char* expr = convert_expression(line, args->inbase, 10);
        unsigned long long result;
        int err = evaluate_expression(expr, &result);
        if (err != 0 || str != NULL || expr == NULL) {
            fprintf(stderr, "Expression \"%s\" cannot be evaluated\n", line);
        } else {
            fprintf(stdout, "Expression (base %d): %s\n", args->inbase, line);
            char* out = convert_int_to_str_any_base(result, args->inbase);
            fprintf(stdout, "Result (base %d): %s\n", args->inbase, out);
            evaluate_expression(expr, &result);
            handle_obase_outputs(args->obases, result);
        }
    }
    fclose(fp);
    fprintf(stdout, "Thanks for using basejump!\n");
    exit(0);
}

/* Evaluate_with_stdin()
 * ____________________
 * Display and expression evaluation if a file is not provided using standard
 *      input.
 *
 * args: Structure containing the provided inbase and obases.
 *
 * Returns: Nothing.
 */
void evaluate_with_stdin(Based* args)
{
    disable_line_buffering();
    char input[65];
    char* expr = calloc(1, sizeof(char));
    int inputsize = 0;
    memset(input, '\0', sizeof(input));
    unsigned long long result;
    int c;

    while ((c = getchar()) != EOF) {
        clear_screen();
        if (isalnum((char)c)) {
            if (inputsize < 64
                    && check_valid_for_inbase((char)c, args->inbase)) {
                input[inputsize] = (char)c;
                inputsize++;
                input[inputsize] = '\0';
            }
        }
        if (c == '+' || c == '-' || c == '/' || c == '*') {
            char* convert = convert_int_to_str_any_base(atoi(input), 10);
            if (input[0] == '\0') {
                expr = realloc(expr, (strlen(expr) + 1) * sizeof(char));
                strcat(expr, convert);
                expr[strlen(expr)] = c;
            } else {
                expr = realloc(expr, (strlen(expr) + 1) * sizeof(char));
                strcat(expr, convert);
                expr[strlen(expr)] = c;
                free(convert);
            }
            memset(input, '\0', sizeof(input));
            inputsize = 0;
        }
        if (c == '\n') {
            char* convert = convert_int_to_str_any_base(atoi(input), 10);
            if (input[0] == '\0') {
                expr = realloc(expr, (strlen(expr) + 1) * sizeof(char));
                strcat(expr, convert);
            } else {
                expr = realloc(expr, (strlen(expr) + 1) * sizeof(char));
                strcat(expr, convert);
                free(convert);
            }
            int err = evaluate_expression(expr, &result);
            if (err == 0) {
                clear_screen();
                fprintf(stdout, "Expression (base %d): %s\n", args->inbase,
                        expr);
                fprintf(stdout, "Result (base %d): %llu\n", args->inbase,
                        result);
                handle_obase_outputs(args->obases, result);
            } else {
                fprintf(stderr, "Expression \"%s\" cannot be evaluated\n",
                        expr);
            }
            memset(input, '\0', sizeof(input));
            inputsize = 0;
            free(expr);
            expr = calloc(1, 1);
        }
        if (c != '\n') {
            clear_screen();

            fprintf(stdout, "Expression (base %d): %s\n", args->inbase, expr);
            fprintf(stdout, "Input (base %d): %s\n", args->inbase, input);

            if (input[0] != '\0') {
                int liveInput = strtol(input, NULL, args->inbase);
                handle_obase_outputs(args->obases, liveInput);
            } else {
                if (strlen(expr) == 0) {
                    handle_obase_outputs(args->obases, atoi(input));
                } else {
                    result = 0; // doesn't work without this for some reason
                    evaluate_expression(expr, &result);
                    handle_obase_outputs(args->obases, result);
                }
            }
        }
        if (c == 127 && inputsize > 0) {
            input[--inputsize] = '\0';
        }
        if (c == 27) {
            free(expr);
            expr = calloc(1, 1);
            memset(input, '\0', sizeof(input));
            inputsize = 0;
        }
    }
    fprintf(stdout, "Thanks for using basejump!\n");
    free(expr);
    enable_line_buffering();
    exit(0);
}

/* main() */
int main(int argc, char* argv[])
{
    Based args;
    if (!verify_args(argc, argv)) {
        fprintf(stderr,
                "Usage: ./basejump [--obases 2..36] [--file string] "
                "[--inbase "
                "2..36]\n");
        exit(15);
    } else {
        save_args(argc, argv, &args);
        if (args.inFile != NULL) {
            check_inFile_open(args.inFile);
            fprintf(stdout, "Welcome to basejump!\n");
            fprintf(stdout, "Written by repository owner.\n");
            if (args.inbase == 0) {
                fprintf(stdout, "Input base set to: 10\n");
                args.inbase = 10;
            } else {
                fprintf(stdout, "Input base set to: %d\n", args.inbase);
            }
            if (args.obases == NULL) {
                fprintf(stdout, "The output bases are: 2, 10, 16\n");
                args.obases = "2,10,16";
            } else {
                print_obases(args.obases);
            }
            evaluate_with_file(&args);
        } else {
            clear_screen();
            fprintf(stdout, "Welcome to basejump!\n");
            fprintf(stdout, "Written by repository owner.\n");
            if (args.inbase == 0) {
                fprintf(stdout, "Input base set to: 10\n");
                args.inbase = 10;
            } else {
                fprintf(stdout, "Input base set to: %d\n", args.inbase);
            }
            if (args.obases == NULL) {
                fprintf(stdout, "The output bases are: 2, 10, 16\n");
                args.obases = "2,10,16";
            } else {
                print_obases(args.obases);
            }
            printf("Enter your numbers and expressions to be converted and "
                   "evaluated.\n");
            evaluate_with_stdin(&args);
        }
    }
    return 0;
}
