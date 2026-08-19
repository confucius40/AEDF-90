#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <unistd.h>

#define MAX_SOURCE 1048576
#define MAX_NAME 128
#define MAX_VALUE 1048576
#define MAX_OUTPUTS 1024
#define MAX_OUTPUT_SIZE 1048576

typedef enum {
    MOOD_CONTENT,
    MOOD_BORED,
    MOOD_SAD,
    MOOD_DEPRESSED,
    MOOD_CONFUSED,
    MOOD_IRRITATED,
    MOOD_ANGRY,
    MOOD_FURIOUS,
    MOOD_PARANOID,
    MOOD_DISGUSTED,
    MOOD_EXHAUSTED,
    MOOD_EXISTENTIALLY_DISTRESSED
} Mood;

typedef struct {
    char *text;
} Output;

typedef struct {
    char *source;
    size_t length;
    size_t pos;

    char application[MAX_NAME];

    Mood compiler_mood;
    Mood program_mood;
    int program_mood_set;

    Output outputs[MAX_OUTPUTS];
    int output_count;

    int statements;
    int declarations;

    int terminated;
} Compiler;

static const char *mood_name(Mood mood)
{
    switch (mood) {
        case MOOD_CONTENT:
            return "CONTENT";
        case MOOD_BORED:
            return "BORED";
        case MOOD_SAD:
            return "SAD";
        case MOOD_DEPRESSED:
            return "DEPRESSED";
        case MOOD_CONFUSED:
            return "CONFUSED";
        case MOOD_IRRITATED:
            return "IRRITATED";
        case MOOD_ANGRY:
            return "ANGRY";
        case MOOD_FURIOUS:
            return "FURIOUS";
        case MOOD_PARANOID:
            return "PARANOID";
        case MOOD_DISGUSTED:
            return "DISGUSTED";
        case MOOD_EXHAUSTED:
            return "EXHAUSTED";
        case MOOD_EXISTENTIALLY_DISTRESSED:
            return "EXISTENTIALLY-DISTRESSED";
    }

    return "UNKNOWN";
}

static const char *mood_requirement(Mood mood)
{
    switch (mood) {
        case MOOD_CONTENT:
            return "CONTENT";
        case MOOD_BORED:
            return "BORED";
        case MOOD_SAD:
            return "SAD";
        case MOOD_DEPRESSED:
            return "SAD";
        case MOOD_CONFUSED:
            return "CONFUSED";
        case MOOD_IRRITATED:
            return "ANGRY";
        case MOOD_ANGRY:
            return "ANGRY";
        case MOOD_FURIOUS:
            return "ANGRY";
        case MOOD_PARANOID:
            return "PARANOID";
        case MOOD_DISGUSTED:
            return "DISGUSTED";
        case MOOD_EXHAUSTED:
            return "SAD";
        case MOOD_EXISTENTIALLY_DISTRESSED:
            return "DEPRESSED";
    }

    return "UNKNOWN";
}

static Mood parse_mood(const char *name)
{
    int i;

    for (i = 0; i <= MOOD_EXISTENTIALLY_DISTRESSED; i++) {
        if (!strcmp(name, mood_name((Mood)i)))
            return (Mood)i;
    }

    return -1;
}

static char *read_file(const char *path, size_t *size)
{
    FILE *file;
    char *data;
    long length;

    file = fopen(path, "rb");

    if (!file)
        return NULL;

    fseek(file, 0, SEEK_END);
    length = ftell(file);
    fseek(file, 0, SEEK_SET);

    if (length < 0 || length >= MAX_SOURCE) {
        fclose(file);
        return NULL;
    }

    data = malloc((size_t)length + 1);

    if (!data) {
        fclose(file);
        return NULL;
    }

    if (fread(data, 1, (size_t)length, file) != (size_t)length) {
        free(data);
        fclose(file);
        return NULL;
    }

    data[length] = '\0';

    fclose(file);

    *size = (size_t)length;

    return data;
}

static void skip_space(Compiler *c)
{
    while (c->source[c->pos] &&
           isspace((unsigned char)c->source[c->pos]))
        c->pos++;
}

static int consume(Compiler *c, const char *text)
{
    size_t length;

    skip_space(c);

    length = strlen(text);

    if (strncmp(c->source + c->pos, text, length))
        return 0;

    c->pos += length;

    return 1;
}

static int literal(Compiler *c, char **result)
{
    size_t start;
    size_t length;
    char *value;

    skip_space(c);

    if (c->source[c->pos] != '{' ||
        c->source[c->pos + 1] != '{')
        return 0;

    c->pos += 2;

    start = c->pos;

    while (c->source[c->pos] &&
           !(c->source[c->pos] == '}' &&
             c->source[c->pos + 1] == '}'))
        c->pos++;

    if (!c->source[c->pos])
        return 0;

    length = c->pos - start;

    value = malloc(length + 1);

    if (!value)
        return 0;

    memcpy(value, c->source + start, length);
    value[length] = '\0';

    c->pos += 2;

    *result = value;

    return 1;
}

static void diagnostic(Compiler *c, const char *code, const char *message)
{
    fprintf(stderr, "\n");
    fprintf(stderr, "ERROR [%s]\n\n", code);

    fprintf(stderr, "CURRENT COMPILER FEELING:\n\n");
    fprintf(stderr, "    %s\n\n", mood_name(c->compiler_mood));

    fprintf(stderr, "%s\n\n", message);

    fprintf(stderr, "COMPILATION STATUS:\n\n");
    fprintf(stderr, "    TERMINATED\n\n");
}

static int fail(Compiler *c, const char *code, const char *message)
{
    diagnostic(c, code, message);
    return 0;
}

static int add_output(Compiler *c, char *text)
{
    if (c->output_count >= MAX_OUTPUTS)
        return fail(
            c,
            "AEDF-OUT-0000000000000001",
            "THE APPLICATION HAS EXCEEDED THE MAXIMUM "
            "ENTERPRISE CHARACTER EMISSION ALLOCATION."
        );

    c->outputs[c->output_count].text = text;
    c->output_count++;

    return 1;
}

static int parse_identification(Compiler *c)
{
    char *name;

    if (!consume(c, "APPLICATION-IDENTIFICATION"))
        return 0;

    if (!consume(c, ":::"))
        return fail(
            c,
            "AEDF-SYN-0000000000000001",
            "APPLICATION IDENTIFICATION WAS NOT PROVIDED WITH "
            "A VALID DECLARATION CHAMBER."
        );

    if (!consume(c, "APPLICATION-IDENTIFIER"))
        return fail(
            c,
            "AEDF-SYN-0000000000000002",
            "APPLICATION IDENTIFIER IS MISSING."
        );

    if (!consume(c, "=>="))
        return fail(
            c,
            "AEDF-SYN-0000000000000003",
            "APPLICATION IDENTIFIER DOES NOT SATISFY "
            "ENTERPRISE ASSIGNMENT REQUIREMENTS."
        );

    if (!literal(c, &name))
        return fail(
            c,
            "AEDF-SYN-0000000000000004",
            "APPLICATION IDENTIFIER MUST BE AN ENTERPRISE LITERAL."
        );

    if (!consume(c, "!!!")) {
        free(name);

        return fail(
            c,
            "AEDF-SYN-0000000000000005",
            "APPLICATION IDENTIFIER WAS NOT PROPERLY TERMINATED."
        );
    }

    if (!consume(c, ";;;")) {
        free(name);

        return fail(
            c,
            "AEDF-SYN-0000000000000006",
            "APPLICATION IDENTIFICATION CHAMBER WAS NOT CLOSED."
        );
    }

    snprintf(
        c->application,
        sizeof(c->application),
        "%s",
        name
    );

    free(name);

    printf(
        "APPLICATION IDENTIFIED AS:\n\n"
        "    %s\n",
        c->application
    );

    return 1;
}

static int parse_feeling(Compiler *c)
{
    char *value;
    Mood mood;

    if (!consume(c, "FEELING-DECLARATION"))
        return 0;

    if (!consume(c, ":::"))
        return fail(
            c,
            "AEDF-EMO-0000000000000001",
            "EMOTIONAL DECLARATION CHAMBER COULD NOT BE ESTABLISHED."
        );

    if (!consume(c, "PROGRAM-FEELING"))
        return fail(
            c,
            "AEDF-EMO-0000000000000002",
            "PROGRAM FEELING WAS NOT DECLARED."
        );

    if (!consume(c, "=>="))
        return fail(
            c,
            "AEDF-EMO-0000000000000003",
            "PROGRAM FEELING WAS NOT ASSIGNED."
        );

    if (!literal(c, &value))
        return fail(
            c,
            "AEDF-EMO-0000000000000004",
            "PROGRAM FEELING MUST BE AN EMOTIONAL LITERAL."
        );

    if (!strcmp(value, "AUTO")) {
        mood = parse_mood(mood_requirement(c->compiler_mood));

        if (mood < 0) {
            free(value);

            return fail(
                c,
                "AEDF-EMO-0000000000000005",
                "THE COMPILER COULD NOT DETERMINE "
                "AN EMOTIONALLY COMPLIANT APPLICATION STATE."
            );
        }

        c->program_mood = mood;
        c->program_mood_set = 1;
    } else {
        mood = parse_mood(value);

        if (mood < 0) {
            free(value);

            return fail(
                c,
                "AEDF-EMO-0000000000000006",
                "THE APPLICATION HAS DECLARED AN EMOTION "
                "UNKNOWN TO THE ENTERPRISE EMOTIONAL REGISTRY."
            );
        }

        c->program_mood = mood;
        c->program_mood_set = 1;
    }

    free(value);

    if (!consume(c, "!!!"))
        return fail(
            c,
            "AEDF-EMO-0000000000000007",
            "PROGRAM FEELING WAS NOT TERMINATED."
        );

    if (!consume(c, ";;;"))
        return fail(
            c,
            "AEDF-EMO-0000000000000008",
            "EMOTIONAL DECLARATION CHAMBER WAS NOT CLOSED."
        );

    if (strcmp(
        mood_requirement(c->compiler_mood),
        mood_name(c->program_mood)
    )) {
        return fail(
            c,
            "AEDF-EMO-0000000000421",
            "EMOTIONAL COMPATIBILITY FAILURE.\n\n"
            "THE PROGRAM'S EMOTIONAL CONDITION DOES NOT ALIGN "
            "WITH THE CURRENT COMPILATION ENVIRONMENT."
        );
    }

    printf(
        "PROGRAM EMOTIONAL CONDITION:\n\n"
        "    %s\n",
        mood_name(c->program_mood)
    );

    return 1;
}

static int parse_output(Compiler *c)
{
    char *text;

    if (!consume(
        c,
        "CAUSE-THE-FOLLOWING-CHARACTER-SEQUENCE"
    ))
        return 0;

    if (!consume(c, "TO-BECOME"))
        return fail(
            c,
            "AEDF-OUT-0000000000000001",
            "CHARACTER SEQUENCE WAS NOT TRANSFORMED "
            "INTO AN OUTPUT DELIVERABLE."
        );

    if (!consume(c, "OUTPUT-DELIVERABLE"))
        return fail(
            c,
            "AEDF-OUT-0000000000000002",
            "OUTPUT DELIVERABLE WAS NOT ESTABLISHED."
        );

    if (!consume(c, "UPON"))
        return fail(
            c,
            "AEDF-OUT-0000000000000003",
            "OUTPUT DESTINATION WAS NOT IDENTIFIED."
        );

    if (!consume(
        c,
        "STANDARD-CHARACTER-EMISSION-INTERFACE"
    ))
        return fail(
            c,
            "AEDF-OUT-0000000000000004",
            "STANDARD CHARACTER EMISSION INTERFACE "
            "WAS NOT IDENTIFIED."
        );

    if (!consume(c, "WHEREBY"))
        return fail(
            c,
            "AEDF-OUT-0000000000000005",
            "OUTPUT PAYLOAD WAS NOT ASSOCIATED "
            "WITH ITS OUTPUT INTERFACE."
        );

    if (!literal(c, &text))
        return fail(
            c,
            "AEDF-OUT-0000000000000006",
            "OUTPUT PAYLOAD MUST BE AN ENTERPRISE LITERAL."
        );

    if (!consume(c, "THEREFORE"))
        return fail(
            c,
            "AEDF-OUT-0000000000000007",
            "OUTPUT OBLIGATION LACKS CAUSAL JUSTIFICATION."
        );

    if (!consume(c, "IMMEDIATELY"))
        return fail(
            c,
            "AEDF-OUT-0000000000000008",
            "OUTPUT OBLIGATION IS NOT IMMEDIATE."
        );

    if (!consume(c, "!!!")) {
        free(text);

        return fail(
            c,
            "AEDF-OUT-0000000000000009",
            "OUTPUT OBLIGATION WAS NOT TERMINATED."
        );
    }

    if (!add_output(c, text)) {
        free(text);
        return 0;
    }

    c->statements++;

    return 1;
}

static int parse_continuity(Compiler *c)
{
    if (!consume(c, "ENTERPRISE-CONTINUITY-DECLARATION"))
        return 0;

    if (!consume(c, ":::"))
        return fail(
            c,
            "AEDF-DECL-0000000000000001",
            "CONTINUITY DECLARATION CHAMBER WAS NOT OPENED."
        );

    if (!consume(c, "THE-PREVIOUS-COMPUTATIONAL-ACTIONS"))
        return fail(
            c,
            "AEDF-DECL-0000000000000002",
            "PREVIOUS COMPUTATIONAL ACTIONS WERE NOT IDENTIFIED."
        );

    if (!consume(c, "ARE-HEREBY"))
        return fail(
            c,
            "AEDF-DECL-0000000000000003",
            "CONTINUITY ASSERTION LACKS FORMAL AUTHORITY."
        );

    if (!consume(c, "DECLARED"))
        return fail(
            c,
            "AEDF-DECL-0000000000000004",
            "CONTINUITY WAS NOT DECLARED."
        );

    if (!consume(c, "TO-REMAIN"))
        return fail(
            c,
            "AEDF-DECL-0000000000000005",
            "CONTINUITY PERSISTENCE WAS NOT ESTABLISHED."
        );

    if (!consume(c, "GENERALLY"))
        return fail(
            c,
            "AEDF-DECL-0000000000000006",
            "CONTINUITY GENERALITY WAS NOT ESTABLISHED."
        );

    if (!consume(c, "CONSISTENT"))
        return fail(
            c,
            "AEDF-DECL-0000000000000007",
            "COMPUTATIONAL CONSISTENCY WAS NOT ESTABLISHED."
        );

    if (!consume(c, "WITH"))
        return fail(
            c,
            "AEDF-DECL-0000000000000008",
            "CONTINUITY TARGET WAS NOT IDENTIFIED."
        );

    if (!consume(c, "APPLICATION-INTENT"))
        return fail(
            c,
            "AEDF-DECL-0000000000000009",
            "APPLICATION INTENT WAS NOT REAFFIRMED."
        );

    if (!consume(c, "THEREFORE"))
        return fail(
            c,
            "AEDF-DECL-0000000000010",
            "CONTINUITY CAUSALITY WAS NOT ESTABLISHED."
        );

    if (!consume(c, "!!!"))
        return fail(
            c,
            "AEDF-DECL-0000000000011",
            "CONTINUITY DECLARATION WAS NOT TERMINATED."
        );

    if (!consume(c, ";;;"))
        return fail(
            c,
            "AEDF-DECL-0000000000012",
            "CONTINUITY DECLARATION CHAMBER WAS NOT CLOSED."
        );

    c->declarations++;
    c->statements = 0;

    printf(
        "ENTERPRISE CONTINUITY STATUS: REAFFIRMED\n"
    );

    return 1;
}

static int parse_termination(Compiler *c)
{
    if (!consume(c, "APPLICATION-TERMINATION"))
        return 0;

    if (!consume(c, ":::"))
        return fail(
            c,
            "AEDF-END-0000000000000001",
            "APPLICATION TERMINATION CHAMBER WAS NOT OPENED."
        );

    if (!consume(c, "DECLARE"))
        return fail(
            c,
            "AEDF-END-0000000000000002",
            "APPLICATION FAILED TO DECLARE TERMINATION."
        );

    if (!consume(c, "APPLICATION"))
        return fail(
            c,
            "AEDF-END-0000000000000003",
            "TERMINATION TARGET WAS NOT IDENTIFIED."
        );

    if (!consume(c, "TO-BE"))
        return fail(
            c,
            "AEDF-END-0000000000000004",
            "TERMINATION STATUS WAS NOT ESTABLISHED."
        );

    if (!consume(c, "SUCCESSFULLY"))
        return fail(
            c,
            "AEDF-END-0000000000000005",
            "APPLICATION REFUSES TO CONFIRM SUCCESS."
        );

    if (!consume(c, "CONCLUDED"))
        return fail(
            c,
            "AEDF-END-0000000000000006",
            "APPLICATION CONCLUSION WAS NOT CONCLUDED."
        );

    if (!consume(c, "THEREFORE"))
        return fail(
            c,
            "AEDF-END-0000000000000007",
            "TERMINATION CAUSALITY WAS NOT ESTABLISHED."
        );

    if (!consume(c, "!!!"))
        return fail(
            c,
            "AEDF-END-0000000000000008",
            "TERMINATION OBLIGATION WAS NOT TERMINATED."
        );

    if (!consume(c, ";;;"))
        return fail(
            c,
            "AEDF-END-0000000000000009",
            "APPLICATION TERMINATION CHAMBER WAS NOT CLOSED."
        );

    c->terminated = 1;

    return 1;
}

static int parse_program(Compiler *c)
{
    int found;

    if (!parse_identification(c))
        return 0;

    skip_space(c);

    if (!parse_feeling(c))
        return 0;

    for (;;) {
        skip_space(c);

        if (!c->source[c->pos])
            break;

        found = 0;

        if (!strncmp(
            c->source + c->pos,
            "ENTERPRISE-CONTINUITY-DECLARATION",
            strlen("ENTERPRISE-CONTINUITY-DECLARATION")
        )) {
            found = 1;

            if (!parse_continuity(c))
                return 0;
        }

        if (!found &&
            !strncmp(
                c->source + c->pos,
                "CAUSE-THE-FOLLOWING-CHARACTER-SEQUENCE",
                strlen("CAUSE-THE-FOLLOWING-CHARACTER-SEQUENCE")
            )) {
            found = 1;

            if (!parse_output(c))
                return 0;
        }

        if (!found &&
            !strncmp(
                c->source + c->pos,
                "APPLICATION-TERMINATION",
                strlen("APPLICATION-TERMINATION")
            )) {
            found = 1;

            if (!parse_termination(c))
                return 0;

            break;
        }

        if (!found)
            return fail(
                c,
                "AEDF-SYN-0000000000009999",
                "THE COMPILER HAS ENCOUNTERED A COMPUTATIONAL "
                "CONSTRUCT WHICH IT DOES NOT RECOGNIZE.\n\n"
                "THE CONSTRUCT MAY BE VALID.\n\n"
                "THE COMPILER DOES NOT CARE."
            );
    }

    if (!c->terminated)
        return fail(
            c,
            "AEDF-END-0000000000010",
            "APPLICATION REACHED THE END OF ITS SOURCE WITHOUT "
            "FORMALLY CONCLUDING ITS EXISTENCE."
        );

    return 1;
}

static void c_string(FILE *out, const char *text)
{
    const unsigned char *p = (const unsigned char *)text;

    fputc('"', out);

    while (*p) {
        switch (*p) {
            case '\\':
                fputs("\\\\", out);
                break;

            case '"':
                fputs("\\\"", out);
                break;

            case '\n':
                fputs("\\n", out);
                break;

            case '\r':
                fputs("\\r", out);
                break;

            case '\t':
                fputs("\\t", out);
                break;

            default:
                if (*p < 32 || *p > 126)
                    fprintf(out, "\\x%02x", *p);
                else
                    fputc(*p, out);
                break;
        }

        p++;
    }

    fputc('"', out);
}

static int generate_c(Compiler *c, const char *path)
{
    FILE *out;
    int i;

    out = fopen(path, "w");

    if (!out)
        return fail(
            c,
            "AEDF-CGEN-0000000000000001",
            "THE ENTERPRISE C TRANSLATION UNIT COULD NOT BE CREATED."
        );

    fprintf(out, "#include <stdio.h>\n");
    fprintf(out, "#include <stdlib.h>\n");
    fprintf(out, "\n");

    fprintf(out, "#define AEDF_ENTERPRISE_SUCCESS 0\n");
    fprintf(out, "#define AEDF_ENTERPRISE_CONFIDENCE 61\n");
    fprintf(out, "\n");

    fprintf(out, "static const char *aedf90_application = ");

    c_string(out, c->application);

    fprintf(out, ";\n");

    fprintf(
        out,
        "static const char *aedf90_feeling = "
    );

    c_string(out, mood_name(c->program_mood));

    fprintf(out, ";\n\n");

    fprintf(
        out,
        "static void aedf90_emit(const char *aedf90_payload)\n"
        "{\n"
        "    fputs(aedf90_payload, stdout);\n"
        "    fputc('\\n', stdout);\n"
        "}\n\n"
    );

    fprintf(
        out,
        "int main(void)\n"
        "{\n"
    );

    fprintf(
        out,
        "    (void)aedf90_application;\n"
        "    (void)aedf90_feeling;\n"
        "    (void)AEDF_ENTERPRISE_CONFIDENCE;\n\n"
    );

    for (i = 0; i < c->output_count; i++) {
        fprintf(out, "    aedf90_emit(");
        c_string(out, c->outputs[i].text);
        fprintf(out, ");\n");
    }

    fprintf(
        out,
        "\n"
        "    return AEDF_ENTERPRISE_SUCCESS;\n"
        "}\n"
    );

    fclose(out);

    return 1;
}

static void cleanup(Compiler *c)
{
    int i;

    for (i = 0; i < c->output_count; i++)
        free(c->outputs[i].text);

    free(c->source);
}

static void usage(const char *program)
{
    fprintf(
        stderr,
        "AEDF-90 ADVANCED ENTERPRISE DEVELOPMENT FRAMEWORK\n\n"
        "USAGE:\n\n"
        "    %s <source.aedf-90> [-o executable]\n"
        "    %s <source.aedf-90> --keep-c\n\n"
        "OPTIONS:\n\n"
        "    -o <file>       Establish native enterprise artifact name\n"
        "    --keep-c        Preserve generated C translation unit\n"
        "    --help          Display this computational guidance\n",
        program,
        program
    );
}

int main(int argc, char **argv)
{
    Compiler compiler;
    const char *source_path;
    const char *output_path;
    char c_path[4096];
    char command[8192];
    int keep_c;
    int i;
    int result;

    memset(&compiler, 0, sizeof(compiler));

    source_path = NULL;
    output_path = NULL;
    keep_c = 0;

    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--help")) {
            usage(argv[0]);
            return 0;
        }

        if (!strcmp(argv[i], "--keep-c")) {
            keep_c = 1;
            continue;
        }

        if (!strcmp(argv[i], "-o")) {
            if (i + 1 >= argc) {
                fprintf(
                    stderr,
                    "ERROR: OUTPUT ARTIFACT DESTINATION WAS OMITTED.\n"
                );

                return 1;
            }

            output_path = argv[++i];
            continue;
        }

        if (!source_path) {
            source_path = argv[i];
            continue;
        }

        fprintf(
            stderr,
            "ERROR: EXCESS COMMAND LINE COMPUTATIONAL MATERIAL.\n"
        );

        return 1;
    }

    if (!source_path) {
        usage(argv[0]);
        return 1;
    }

    if (!output_path) {
        size_t length = strlen(source_path);

        output_path = "a.out";

        if (length > 9 &&
            !strcmp(source_path + length - 9, ".aedf-90")) {
            static char generated_name[4096];

            if (length - 9 >= sizeof(generated_name) - 1) {
                fprintf(
                    stderr,
                    "ERROR: SOURCE NAME EXCEEDS ENTERPRISE NAMING CAPACITY.\n"
                );

                return 1;
            }

            memcpy(
                generated_name,
                source_path,
                length - 9
            );

            generated_name[length - 9] = '\0';

            output_path = generated_name;
        }
    }

    compiler.source = read_file(
        source_path,
        &compiler.length
    );

    if (!compiler.source) {
        fprintf(
            stderr,
            "ERROR [AEDF-IO-0000000000000001]\n\n"
            "THE REQUESTED APPLICATION SOURCE COULD NOT BE ACQUIRED.\n"
        );

        return 1;
    }

    srand((unsigned)time(NULL));

    compiler.compiler_mood =
        (Mood)(rand() % (MOOD_EXISTENTIALLY_DISTRESSED + 1));

    printf(
        "AEDF-90 ADVANCED ENTERPRISE DEVELOPMENT FRAMEWORK COMPILER\n"
        "VERSION 90.4\n\n"
        "INITIALIZING ENTERPRISE COMPILATION ENVIRONMENT...\n\n"
        "COMPILER EMOTIONAL STATE:\n\n"
        "    %s\n\n"
        "EMOTIONAL ALIGNMENT REQUIREMENT:\n\n"
        "    %s\n\n"
        "COMMENCING COMPUTATIONAL COMPLIANCE PROCESS...\n\n",
        mood_name(compiler.compiler_mood),
        mood_requirement(compiler.compiler_mood)
    );

    result = parse_program(&compiler);

    if (!result) {
        cleanup(&compiler);
        return 1;
    }

    snprintf(
        c_path,
        sizeof(c_path),
        ".aedf90-%ld.c",
        (long)getpid()
    );

    printf(
        "\n"
        "================================================================\n"
        "AEDF-90 NATIVE TRANSLATION\n"
        "================================================================\n\n"
        "TARGET LANGUAGE:\n\n"
        "    C\n\n"
        "TRANSLATION UNIT:\n\n"
        "    %s\n\n"
        "NATIVE ARTIFACT:\n\n"
        "    %s\n\n"
        "EMOTIONAL STATUS:\n\n"
        "    %s\n\n"
        "ENTERPRISE CONFIDENCE:\n\n"
        "    61%%\n\n"
        "GENERATING STRATEGIC C REPRESENTATION...\n",
        c_path,
        output_path,
        mood_name(compiler.program_mood)
    );

    if (!generate_c(&compiler, c_path)) {
        cleanup(&compiler);
        return 1;
    }

    printf(
        "C TRANSLATION:\n\n"
        "    SUCCESS\n\n"
        "INVOLVING SYSTEM COMPILER...\n\n"
    );

    snprintf(
        command,
        sizeof(command),
        "cc -std=c11 -O2 -o \"%s\" \"%s\"",
        output_path,
        c_path
    );

    result = system(command);

    if (result != 0) {
        diagnostic(
            &compiler,
            "AEDF-CGEN-0000000000000099",
            "THE GENERATED C TRANSLATION UNIT WAS REJECTED "
            "BY THE NATIVE COMPILATION ENVIRONMENT.\n\n"
            "THIS MAY INDICATE A FAILURE OF ENTERPRISE ALIGNMENT."
        );

        if (!keep_c)
            remove(c_path);

        cleanup(&compiler);

        return 1;
    }

    if (!keep_c)
        remove(c_path);

    printf(
        "NATIVE COMPILATION:\n\n"
        "    SUCCESS\n\n"
        "EXECUTABLE:\n\n"
        "    %s\n\n"
        "SOURCE STATUS:\n\n"
        "    ACCEPTED\n\n"
        "SEMANTIC STATUS:\n\n"
        "    QUESTIONABLE\n\n"
        "COMPILATION RESULT:\n\n"
        "    SUCCESS\n\n"
        "THE ENTERPRISE ARTIFACT HAS BEEN GENERATED.\n"
        "THE COMPILER HAS DECIDED NOT TO INVESTIGATE FURTHER.\n",
        output_path
    );

    cleanup(&compiler);

    return 0;
}
