#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#define MAX_SOURCE 1048576
#define MAX_VARS 128
#define MAX_NAME 128
#define MAX_VALUE 1048576
#define DECLARATION_INTERVAL 6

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
    char name[MAX_NAME];
    char *value;
} Variable;

typedef struct {
    char *source;
    size_t length;
    size_t pos;
    Variable vars[MAX_VARS];
    int var_count;
    int statements;
    int declarations;
    Mood compiler_mood;
    Mood program_mood;
    int program_mood_set;
} Compiler;

static const char *mood_name(Mood mood)
{
    switch (mood) {
        case MOOD_CONTENT: return "CONTENT";
        case MOOD_BORED: return "BORED";
        case MOOD_SAD: return "SAD";
        case MOOD_DEPRESSED: return "DEPRESSED";
        case MOOD_CONFUSED: return "CONFUSED";
        case MOOD_IRRITATED: return "IRRITATED";
        case MOOD_ANGRY: return "ANGRY";
        case MOOD_FURIOUS: return "FURIOUS";
        case MOOD_PARANOID: return "PARANOID";
        case MOOD_DISGUSTED: return "DISGUSTED";
        case MOOD_EXHAUSTED: return "EXHAUSTED";
        case MOOD_EXISTENTIALLY_DISTRESSED: return "EXISTENTIALLY-DISTRESSED";
    }

    return "UNKNOWN";
}

static const char *mood_alignment(Mood mood)
{
    switch (mood) {
        case MOOD_CONTENT: return "CONTENT";
        case MOOD_BORED: return "BORED";
        case MOOD_SAD: return "SAD";
        case MOOD_DEPRESSED: return "SAD";
        case MOOD_CONFUSED: return "CONFUSED";
        case MOOD_IRRITATED: return "ANGRY";
        case MOOD_ANGRY: return "ANGRY";
        case MOOD_FURIOUS: return "ANGRY";
        case MOOD_PARANOID: return "PARANOID";
        case MOOD_DISGUSTED: return "DISGUSTED";
        case MOOD_EXHAUSTED: return "SAD";
        case MOOD_EXISTENTIALLY_DISTRESSED: return "DEPRESSED";
    }

    return "UNKNOWN";
}

static int mood_compatible(Mood compiler, Mood program)
{
    const char *required = mood_alignment(compiler);
    const char *actual = mood_name(program);

    if (!strcmp(required, actual))
        return 1;

    if (compiler == MOOD_DEPRESSED && program == MOOD_SAD)
        return 1;

    if (compiler == MOOD_FURIOUS && program == MOOD_ANGRY)
        return 1;

    if (compiler == MOOD_IRRITATED && program == MOOD_ANGRY)
        return 1;

    if (compiler == MOOD_EXHAUSTED && program == MOOD_SAD)
        return 1;

    return 0;
}

static Mood parse_mood(const char *s)
{
    Mood mood;

    for (mood = MOOD_CONTENT; mood <= MOOD_EXISTENTIALLY_DISTRESSED; mood++) {
        if (!strcmp(s, mood_name(mood)))
            return mood;
    }

    return -1;
}

static char *read_file(const char *path, size_t *length)
{
    FILE *file;
    char *buffer;
    long size;

    file = fopen(path, "rb");
    if (!file)
        return NULL;

    fseek(file, 0, SEEK_END);
    size = ftell(file);
    fseek(file, 0, SEEK_SET);

    if (size < 0 || size >= MAX_SOURCE) {
        fclose(file);
        return NULL;
    }

    buffer = malloc((size_t)size + 1);
    if (!buffer) {
        fclose(file);
        return NULL;
    }

    if (fread(buffer, 1, (size_t)size, file) != (size_t)size) {
        free(buffer);
        fclose(file);
        return NULL;
    }

    buffer[size] = '\0';
    fclose(file);

    *length = (size_t)size;
    return buffer;
}

static int write_file(const char *path, const char *data)
{
    FILE *file = fopen(path, "wb");

    if (!file)
        return 0;

    fwrite(data, 1, strlen(data), file);
    fclose(file);
    return 1;
}

static void skip_space(Compiler *c)
{
    while (c->source[c->pos] &&
           isspace((unsigned char)c->source[c->pos]))
        c->pos++;
}

static int consume(Compiler *c, const char *text)
{
    size_t n;

    skip_space(c);
    n = strlen(text);

    if (strncmp(c->source + c->pos, text, n))
        return 0;

    c->pos += n;
    return 1;
}

static int consume_literal(Compiler *c, char **out)
{
    size_t start;
    size_t end;
    size_t length;
    char *value;

    skip_space(c);

    if (c->source[c->pos] != '{' || c->source[c->pos + 1] != '{')
        return 0;

    c->pos += 2;
    start = c->pos;

    while (c->source[c->pos] &&
           !(c->source[c->pos] == '}' &&
             c->source[c->pos + 1] == '}'))
        c->pos++;

    if (!c->source[c->pos])
        return 0;

    end = c->pos;
    length = end - start;

    value = malloc(length + 1);
    if (!value)
        return 0;

    memcpy(value, c->source + start, length);
    value[length] = '\0';

    c->pos += 2;
    *out = value;

    return 1;
}

static int consume_identifier(Compiler *c, char *out, size_t out_size)
{
    size_t start;
    size_t length;

    skip_space(c);

    if (c->source[c->pos] != '[' ||
        c->source[c->pos + 1] != '[')
        return 0;

    c->pos += 2;
    start = c->pos;

    while (c->source[c->pos] &&
           !(c->source[c->pos] == ']' &&
             c->source[c->pos + 1] == ']'))
        c->pos++;

    if (!c->source[c->pos])
        return 0;

    length = c->pos - start;

    if (length >= out_size)
        return 0;

    memcpy(out, c->source + start, length);
    out[length] = '\0';

    c->pos += 2;
    return 1;
}

static Variable *find_variable(Compiler *c, const char *name)
{
    int i;

    for (i = 0; i < c->var_count; i++) {
        if (!strcmp(c->vars[i].name, name))
            return &c->vars[i];
    }

    return NULL;
}

static int set_variable(Compiler *c, const char *name, const char *value)
{
    Variable *var = find_variable(c, name);
    char *copy;

    copy = malloc(strlen(value) + 1);
    if (!copy)
        return 0;

    strcpy(copy, value);

    if (var) {
        free(var->value);
        var->value = copy;
        return 1;
    }

    if (c->var_count >= MAX_VARS) {
        free(copy);
        return 0;
    }

    strncpy(c->vars[c->var_count].name, name, MAX_NAME - 1);
    c->vars[c->var_count].name[MAX_NAME - 1] = '\0';
    c->vars[c->var_count].value = copy;
    c->var_count++;

    return 1;
}

static void diagnostic_header(Compiler *c, const char *code)
{
    fprintf(stderr, "\nERROR [%s]\n\n", code);
    fprintf(stderr, "CURRENT COMPILER FEELING:\n\n");
    fprintf(stderr, "    %s\n\n", mood_name(c->compiler_mood));
}

static int fail(Compiler *c, const char *code, const char *message)
{
    diagnostic_header(c, code);
    fprintf(stderr, "%s\n\n", message);
    fprintf(stderr, "COMPILATION STATUS:\n\n");
    fprintf(stderr, "    TERMINATED\n\n");
    return 0;
}

static int require_continuity(Compiler *c)
{
    if (c->statements < DECLARATION_INTERVAL)
        return 1;

    if (c->statements % DECLARATION_INTERVAL != 0)
        return fail(
            c,
            "AEDF-DECL-0000000000000047",
            "MANDATORY ENTERPRISE-CONTINUITY DECLARATION ABSENT.\n\n"
            "THE COMPILER HAS OBSERVED EXCESS COMPUTATIONAL ACTIVITY.\n\n"
            "THE SPECIFICATION DOES NOT EXPLAIN WHY THIS MATTERS.\n\n"
            "THE REQUIREMENT REMAINS MANDATORY."
        );

    return 1;
}

static int parse_application_identification(Compiler *c)
{
    char *id = NULL;

    if (!consume(c, "APPLICATION-IDENTIFICATION"))
        return 0;

    if (!consume(c, ":::"))
        return fail(
            c,
            "AEDF-SYN-0000000000000001",
            "APPLICATION IDENTIFICATION WAS ANNOUNCED WITHOUT A DECLARATION CHAMBER."
        );

    if (!consume(c, "APPLICATION-IDENTIFIER"))
        return fail(
            c,
            "AEDF-SYN-0000000000000002",
            "APPLICATION IDENTIFIER WAS NOT PROVIDED."
        );

    if (!consume(c, "=>="))
        return fail(
            c,
            "AEDF-SYN-0000000000000003",
            "APPLICATION IDENTIFIER WAS NOT ASSIGNED USING THE REQUIRED ENTERPRISE ASSIGNMENT OPERATOR."
        );

    if (!consume_literal(c, &id))
        return fail(
            c,
            "AEDF-SYN-0000000000000004",
            "APPLICATION IDENTIFIER MUST BE REPRESENTED AS AN ENTERPRISE CHARACTER SEQUENCE."
        );

    if (!consume(c, "!!!"))
        return fail(
            c,
            "AEDF-SYN-0000000000000005",
            "APPLICATION IDENTIFIER WAS NOT TERMINATED."
        );

    if (!consume(c, ";;;")) {
        free(id);
        return fail(
            c,
            "AEDF-SYN-0000000000000006",
            "APPLICATION IDENTIFICATION DECLARATION CHAMBER WAS NOT CLOSED."
        );
    }

    printf("APPLICATION IDENTIFIED AS:\n\n    %s\n", id);
    free(id);

    return 1;
}

static int parse_feeling(Compiler *c)
{
    char *value = NULL;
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
            "THE PROGRAM FAILED TO DECLARE ITS EMOTIONAL CONDITION."
        );

    if (!consume(c, "=>="))
        return fail(
            c,
            "AEDF-EMO-0000000000000003",
            "PROGRAM FEELING WAS NOT ASSIGNED THROUGH THE APPROVED EMOTIONAL ASSIGNMENT PROCEDURE."
        );

    if (!consume_literal(c, &value))
        return fail(
            c,
            "AEDF-EMO-0000000000000004",
            "PROGRAM FEELING MUST BE PROVIDED AS AN EMOTIONAL LITERAL."
        );

    mood = parse_mood(value);

    if (!strcmp(value, "AUTO")) {
        c->program_mood = c->compiler_mood;
        c->program_mood_set = 1;
    } else if (mood >= 0) {
        c->program_mood = mood;
        c->program_mood_set = 1;
    } else {
        free(value);
        return fail(
            c,
            "AEDF-EMO-0000000000000005",
            "THE PROVIDED EMOTIONAL CONDITION IS NOT RECOGNIZED BY THE AEDF-90 EMOTIONAL REGISTRY."
        );
    }

    free(value);

    if (!consume(c, "!!!"))
        return fail(
            c,
            "AEDF-EMO-0000000000000006",
            "EMOTIONAL DECLARATION WAS NOT TERMINATED."
        );

    if (!consume(c, ";;;"))
        return fail(
            c,
            "AEDF-EMO-0000000000000007",
            "EMOTIONAL DECLARATION CHAMBER WAS NOT CLOSED."
        );

    if (!mood_compatible(c->compiler_mood, c->program_mood))
        return fail(
            c,
            "AEDF-EMO-0000000000000421",
            "EMOTIONAL COMPATIBILITY FAILURE.\n\n"
            "THE PROGRAM'S EMOTIONAL CONDITION DOES NOT ALIGN WITH "
            "THE CURRENT COMPILATION ENVIRONMENT."
        );

    printf(
        "PROGRAM EMOTIONAL CONDITION:\n\n    %s\n\n",
        mood_name(c->program_mood)
    );

    return 1;
}

static int parse_output(Compiler *c)
{
    char *value = NULL;

    if (!consume(c, "CAUSE-THE-FOLLOWING-CHARACTER-SEQUENCE"))
        return 0;

    if (!consume(c, "TO-BECOME"))
        return fail(
            c,
            "AEDF-SYN-0000000010",
            "CHARACTER SEQUENCE WAS NOT SUBJECTED TO THE REQUIRED ENTERPRISE TRANSFORMATION."
        );

    if (!consume(c, "OUTPUT-DELIVERABLE"))
        return fail(
            c,
            "AEDF-SYN-0000000011",
            "OUTPUT DELIVERABLE WAS NOT ESTABLISHED."
        );

    if (!consume(c, "UPON"))
        return fail(
            c,
            "AEDF-SYN-0000000012",
            "OUTPUT DESTINATION WAS NOT DECLARED."
        );

    if (!consume(c, "STANDARD-CHARACTER-EMISSION-INTERFACE"))
        return fail(
            c,
            "AEDF-SYN-0000000013",
            "STANDARD CHARACTER EMISSION INTERFACE WAS NOT IDENTIFIED."
        );

    if (!consume(c, "WHEREBY"))
        return fail(
            c,
            "AEDF-SYN-0000000014",
            "CHARACTER SEQUENCE WAS NOT ASSOCIATED WITH AN OUTPUT OBLIGATION."
        );

    if (!consume_literal(c, &value))
        return fail(
            c,
            "AEDF-SYN-0000000015",
            "OUTPUT CONTENT MUST BE PROVIDED AS A CHARACTER SEQUENCE."
        );

    if (!consume(c, "THEREFORE"))
        return fail(
            c,
            "AEDF-SYN-0000000016",
            "OUTPUT OBLIGATION DOES NOT CONTAIN THE REQUIRED CAUSAL QUALIFIER."
        );

    if (!consume(c, "IMMEDIATELY"))
        return fail(
            c,
            "AEDF-SYN-0000000017",
            "OUTPUT DELIVERY HAS NOT BEEN DECLARED IMMEDIATE."
        );

    if (!consume(c, "!!!")) {
        free(value);
        return fail(
            c,
            "AEDF-SYN-0000000018",
            "OUTPUT OBLIGATION WAS NOT TERMINATED."
        );
    }

    printf("%s\n", value);
    free(value);

    c->statements++;

    return require_continuity(c);
}

static int parse_continuity(Compiler *c)
{
    if (!consume(c, "ENTERPRISE-CONTINUITY-DECLARATION"))
        return 0;

    if (!consume(c, ":::"))
        return fail(
            c,
            "AEDF-DECL-0000000050",
            "CONTINUITY DECLARATION CHAMBER WAS NOT OPENED."
        );

    if (!consume(c, "THE-PREVIOUS-COMPUTATIONAL-ACTIONS"))
        return fail(
            c,
            "AEDF-DECL-0000000051",
            "CONTINUITY DECLARATION DOES NOT IDENTIFY PREVIOUS COMPUTATIONAL ACTIONS."
        );

    if (!consume(c, "ARE-HEREBY"))
        return fail(
            c,
            "AEDF-DECL-0000000052",
            "CONTINUITY DECLARATION IS NOT FORMALLY ASSERTIVE."
        );

    if (!consume(c, "DECLARED"))
        return fail(
            c,
            "AEDF-DECL-0000000053",
            "CONTINUITY DECLARATION WAS NOT DECLARED."
        );

    if (!consume(c, "TO-REMAIN"))
        return fail(
            c,
            "AEDF-DECL-0000000054",
            "CONTINUITY STATUS WAS NOT ESTABLISHED."
        );

    if (!consume(c, "GENERALLY"))
        return fail(
            c,
            "AEDF-DECL-0000000055",
            "CONTINUITY DECLARATION LACKS GENERALITY."
        );

    if (!consume(c, "CONSISTENT"))
        return fail(
            c,
            "AEDF-DECL-0000000056",
            "CONTINUITY DECLARATION IS NOT CONSISTENT."
        );

    if (!consume(c, "WITH"))
        return fail(
            c,
            "AEDF-DECL-0000000057",
            "CONTINUITY DECLARATION HAS NO ASSOCIATED CONTEXT."
        );

    if (!consume(c, "APPLICATION-INTENT"))
        return fail(
            c,
            "AEDF-DECL-0000000058",
            "APPLICATION INTENT WAS NOT REAFFIRMED."
        );

    if (!consume(c, "THEREFORE"))
        return fail(
            c,
            "AEDF-DECL-0000000059",
            "CONTINUITY DECLARATION LACKS CAUSAL FINALIZATION."
        );

    if (!consume(c, "!!!"))
        return fail(
            c,
            "AEDF-DECL-0000000060",
            "CONTINUITY DECLARATION WAS NOT TERMINATED."
        );

    if (!consume(c, ";;;"))
        return fail(
            c,
            "AEDF-DECL-0000000061",
            "CONTINUITY DECLARATION CHAMBER WAS NOT CLOSED."
        );

    c->declarations++;
    c->statements = 0;

    printf("ENTERPRISE CONTINUITY STATUS: REAFFIRMED\n");

    return 1;
}

static int parse_self_read(Compiler *c)
{
    char name[MAX_NAME];

    if (!consume(c, "[[SELF]]"))
        return 0;

    if (!consume(c, "=>READ=>"))
        return fail(
            c,
            "AEDF-SELF-0000000000000001",
            "SELF SOURCE ACCESS WAS REQUESTED USING AN UNAUTHORIZED READ PROCEDURE."
        );

    if (!consume_identifier(c, name, sizeof(name)))
        return fail(
            c,
            "AEDF-SELF-0000000000000002",
            "SELF SOURCE DESTINATION MUST BE A VALID ENTERPRISE IDENTIFIER."
        );

    if (!consume(c, "!!!"))
        return fail(
            c,
            "AEDF-SELF-0000000000000003",
            "SELF SOURCE ACQUISITION WAS NOT TERMINATED."
        );

    if (!set_variable(c, name, c->source))
        return fail(
            c,
            "AEDF-SELF-0000000000000004",
            "THE PROGRAM ATTEMPTED TO REMEMBER ITSELF AND FAILED."
        );

    c->statements++;

    return require_continuity(c);
}

static int parse_self_write(Compiler *c)
{
    char name[MAX_NAME];
    char *value = NULL;
    Variable *var;

    if (!consume(c, "[[SELF]]"))
        return 0;

    if (!consume(c, "=>WRITE<="))
        return fail(
            c,
            "AEDF-SELF-0000000000010",
            "SELF MODIFICATION WAS NOT REQUESTED THROUGH THE APPROVED ENTERPRISE MUTATION OPERATOR."
        );

    skip_space(c);

    if (c->source[c->pos] == '[' &&
        c->source[c->pos + 1] == '[') {

        if (!consume_identifier(c, name, sizeof(name)))
            return fail(
                c,
                "AEDF-SELF-0000000011",
                "SELF MODIFICATION SOURCE IDENTIFIER IS INVALID."
            );

        var = find_variable(c, name);

        if (!var)
            return fail(
                c,
                "AEDF-SELF-0000000012",
                "SELF MODIFICATION REQUESTED A VARIABLE WHICH DOES NOT EXIST."
            );

        value = malloc(strlen(var->value) + 1);

        if (!value)
            return fail(
                c,
                "AEDF-SELF-0000000013",
                "THE PROGRAM COULD NOT ALLOCATE MEMORY FOR ITS OWN EXISTENCE."
            );

        strcpy(value, var->value);
    } else {
        if (!consume_literal(c, &value))
            return fail(
                c,
                "AEDF-SELF-0000000014",
                "SELF MODIFICATION REQUIRES A SOURCE LITERAL OR SOURCE VARIABLE."
            );
    }

    if (!consume(c, "!!!")) {
        free(value);
        return fail(
            c,
            "AEDF-SELF-0000000015",
            "SELF MODIFICATION WAS NOT TERMINATED."
        );
    }

    free(c->source);
    c->source = value;
    c->length = strlen(value);
    c->pos = 0;
    c->statements = 0;

    printf(
        "SELF-MODIFICATION SUCCESSFUL.\n"
        "THE APPLICATION HAS CHANGED ITS OWN SOURCE.\n"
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
            "APPLICATION HAS FAILED TO DECLARE ITS OWN TERMINATION."
        );

    if (!consume(c, "APPLICATION"))
        return fail(
            c,
            "AEDF-END-0000000000000003",
            "TERMINATION OBJECT WAS NOT IDENTIFIED."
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
            "APPLICATION REFUSES TO CONFIRM SUCCESSFUL TERMINATION."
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
            "TERMINATION REQUIRES A CAUSAL TERMINATION QUALIFIER."
        );

    if (!consume(c, "!!!"))
        return fail(
            c,
            "AEDF-END-0000000000000008",
            "APPLICATION TERMINATION OBLIGATION WAS NOT TERMINATED."
        );

    if (!consume(c, ";;;"))
        return fail(
            c,
            "AEDF-END-0000000000000009",
            "APPLICATION TERMINATION CHAMBER WAS NOT CLOSED."
        );

    return 1;
}

static int parse_program(Compiler *c)
{
    skip_space(c);

    if (!parse_application_identification(c))
        return 0;

    skip_space(c);

    if (strncmp(
        c->source + c->pos,
        "FEELING-DECLARATION",
        strlen("FEELING-DECLARATION")
    ) == 0) {
        if (!parse_feeling(c))
            return 0;
    } else {
        return fail(
            c,
            "AEDF-EMO-0000000000000000",
            "APPLICATION FAILED TO DECLARE AN EMOTIONAL CONDITION.\n\n"
            "AEDF-90 APPLICATIONS ARE NOT PERMITTED TO BE EMOTIONALLY NEUTRAL."
        );
    }

    for (;;) {
        skip_space(c);

        if (!c->source[c->pos])
            break;

        if (!strncmp(
            c->source + c->pos,
            "APPLICATION-TERMINATION",
            strlen("APPLICATION-TERMINATION")
        )) {
            if (!parse_termination(c))
                return 0;
            break;
        }

        if (!strncmp(
            c->source + c->pos,
            "ENTERPRISE-CONTINUITY-DECLARATION",
            strlen("ENTERPRISE-CONTINUITY-DECLARATION")
        )) {
            if (!parse_continuity(c))
                return 0;
            continue;
        }

        if (!strncmp(
            c->source + c->pos,
            "CAUSE-THE-FOLLOWING-CHARACTER-SEQUENCE",
            strlen("CAUSE-THE-FOLLOWING-CHARACTER-SEQUENCE")
        )) {
            if (!parse_output(c))
                return 0;
            continue;
        }

        if (!strncmp(
            c->source + c->pos,
            "[[SELF]]=>READ=>",
            strlen("[[SELF]]=>READ=>")
        ) || !strncmp(
            c->source + c->pos,
            "[[SELF]]",
            strlen("[[SELF]]")
        )) {
            size_t save = c->pos;

            if (parse_self_read(c))
                continue;

            c->pos = save;

            if (parse_self_write(c))
                continue;

            return 0;
        }

        return fail(
            c,
            "AEDF-SYN-0000000000009999",
            "THE COMPILER HAS ENCOUNTERED A COMPUTATIONAL CONSTRUCT "
            "WHICH IT DOES NOT RECOGNIZE.\n\n"
            "THE CONSTRUCT MAY BE VALID.\n\n"
            "THE COMPILER DOES NOT CARE."
        );
    }

    return 1;
}

static void free_compiler(Compiler *c)
{
    int i;

    for (i = 0; i < c->var_count; i++)
        free(c->vars[i].value);

    free(c->source);
}

int main(int argc, char **argv)
{
    Compiler compiler;
    int result;

    memset(&compiler, 0, sizeof(compiler));

    if (argc != 2) {
        fprintf(
            stderr,
            "AEDF-90 COMPILATION INTERFACE\n\n"
            "USAGE:\n\n"
            "    %s APPLICATION.AEDF\n\n"
            "ARGUMENT COUNT COMPLIANCE FAILURE.\n",
            argv[0]
        );
        return 1;
    }

    compiler.source = read_file(argv[1], &compiler.length);

    if (!compiler.source) {
        fprintf(
            stderr,
            "ERROR [AEDF-IO-0000000000000001]\n\n"
            "THE REQUESTED APPLICATION SOURCE COULD NOT BE ACQUIRED.\n\n"
            "THE FILE MAY NOT EXIST.\n"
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
        "MANDATORY CONTINUITY INTERVAL:\n\n"
        "    %d EXECUTABLE STATEMENTS\n\n"
        "COMMENCING COMPUTATIONAL COMPLIANCE PROCESS...\n\n",
        mood_name(compiler.compiler_mood),
        mood_alignment(compiler.compiler_mood),
        DECLARATION_INTERVAL
    );

    result = parse_program(&compiler);

    if (result) {
        printf(
            "\n"
            "================================================================\n"
            "AEDF-90 COMPILATION REPORT\n"
            "================================================================\n\n"
            "SOURCE STATUS:\n\n"
            "    ACCEPTED\n\n"
            "SEMANTIC STATUS:\n\n"
            "    QUESTIONABLE\n\n"
            "EMOTIONAL STATUS:\n\n"
            "    %s\n\n"
            "ENTERPRISE CONFIDENCE:\n\n"
            "    61%%\n\n"
            "COMPILER FEELING:\n\n"
            "    %s\n\n"
            "COMPILATION RESULT:\n\n"
            "    SUCCESS\n\n",
            mood_name(compiler.program_mood),
            mood_name(compiler.compiler_mood)
        );
    }

    free_compiler(&compiler);

    return result ? 0 : 1;
}
